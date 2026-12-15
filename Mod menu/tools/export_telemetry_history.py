#!/usr/bin/env python3
"""Consolida capturas locais, sem abrir o jogo nem acessar memoria de processo."""
import argparse
import collections
import configparser
import csv
from datetime import datetime, timezone
import hashlib
import io
import json
import logging
import math
from pathlib import Path
import struct

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parent
LOG = logging.getLogger("nfsmod.history")
DATE = "2026-12-10"
ROLES = {
    ("C++", "Saldo garagem"): "money_fixed",
    ("C++", "Copia HUD"): "money_variable",
    ("C++", "Corrida"): "money_aux_cpp",
    ("Python", "Saldo garagem"): "money_variable_alias_python",
    ("Python", "Corrida"): "money_race",
    ("Python", "Copia HUD"): "money_race_copy",
}
LIMITATIONS = [
    "Valores historicos; nenhuma leitura runtime feita pelo exportador.",
    "Cada captura permanece separada por arquivo, PID e horario; VAs nao sao reutilizaveis.",
    "O monitor so registra alteracoes e floats finitos entre 0.001 e 10000; nao e dump integral.",
    "Ultimo float registrado/summary.last nao demonstra valor no encerramento da captura.",
    "Minimos/maximos recalculados incluem before e value; o summary antigo pode omitir extremos de reentrada no filtro.",
    "Offsets candidatos sao deslocamentos de vizinhanca, sem layout, propriedade ou semantica comprovados.",
    "Snapshots e leituras de ponteiros nao sao atomicos; contexto monetario antecede o evento float.",
    "A diferenca historica de oito bytes entre C e P nao substitui a desreferencia de C.",
    "Campos Data nao demonstram vida, nitro ou velocidade atuais do jogador.",
    "Readback de escrita monetaria nao prova persistencia; a engine pode sobrescrever.",
]


def integer(value):
    return int(value, 0) if isinstance(value, str) else int(value)


def hx(value):
    return hex(value) if value is not None else None


def utc(value):
    return datetime.fromtimestamp(value, timezone.utc).isoformat()


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def source_info(path):
    try:
        name = path.resolve().relative_to(PROJECT).as_posix()
    except ValueError:
        name = str(path.resolve())
    return {"path": name, "bytes": path.stat().st_size, "sha256": digest(path)}


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def snapshot_objects(rows, fields):
    objects = collections.defaultdict(set)
    for mode, name, address, value, error in rows:
        if address and name in fields:
            objects[mode].add(address - fields[name])
    if any(len(values) != 1 for values in objects.values()):
        raise ValueError("Snapshot com bases inconsistentes entre campos do mesmo percurso")
    return {mode: next(iter(values)) for mode, values in objects.items()}


def money_relations(rows):
    values = {ROLES.get((r[0], r[1]), str(r[:2])): r[3] for r in rows if not r[4]}
    def check(names, predicate):
        args = [values.get(name) for name in names]
        return predicate(*args) if all(v is not None for v in args) else None
    return {
        "variable_equals_fixed_plus_race": check(
            ("money_variable", "money_fixed", "money_race"), lambda v, f, r: v == f + r),
        "race_copy_equals_race": check(
            ("money_race_copy", "money_race"), lambda c, r: c == r),
        "cpp_variable_equals_python_alias": check(
            ("money_variable", "money_variable_alias_python"), lambda c, p: c == p),
    }


def load_capture(path):
    events, candidates, kinds = [], {}, collections.Counter()
    context, start, summary, previous_at = {}, None, None, -math.inf
    context_at = None
    for line_number, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        if not line.strip():
            continue
        try:
            raw = json.loads(line)
            at, kind = raw["at"], raw["kind"]
            if not isinstance(at, (int, float)) or not math.isfinite(at) or at < previous_at:
                raise ValueError("timestamp invalido ou fora de ordem")
            previous_at = at
            if start is None and kind != "start":
                raise ValueError("primeiro evento deve ser start")
            if kind == "start":
                if start is not None:
                    raise ValueError("mais de um start no mesmo arquivo")
                start = raw
                fields = start["config"]["fields"]
            event = dict(raw, source_line=line_number, at_utc=utc(at))
            if kind == "money":
                context = snapshot_objects(raw["rows"], fields)
                context_at = at
                event["derived"] = {
                    "objects": {k: hx(v) for k, v in context.items()},
                    "relations": money_relations(raw["rows"]),
                    "rows": [{"id": ROLES.get((mode, name)), "mode": mode, "field": name,
                              "address": hx(addr) if addr else None, "value_int32": value,
                              "error": error} for mode, name, addr, value, error in raw["rows"]],
                }
            elif kind == "float_change":
                address = integer(raw["address"])
                before, after = raw["before"], raw["value"]
                if any(not math.isfinite(v) or not 0.001 <= v <= 10000 for v in (before, after)):
                    raise ValueError("float fora do filtro documentado do monitor")
                if before == after:
                    raise ValueError("float_change sem alteracao")
                center = address - raw["offset_from_center"]
                modes = [m for m, obj in context.items() if obj + fields["Saldo garagem"] == center]
                trusted = bool(modes)
                cpp = address - context["C++"] if trusted and "C++" in context else None
                py = address - context["Python"] if trusted and "Python" in context else None
                derived = {
                    "monitor_center": hx(center), "monitor_center_modes": modes,
                    "context_at": context_at, "context_age_seconds": at - context_at if context_at else None,
                    "context_objects": {k: hx(v) for k, v in context.items()},
                    "cpp_displacement": cpp, "cpp_displacement_hex": hx(cpp),
                    "python_displacement": py, "python_displacement_hex": hx(py),
                    "qualification": "derived_neighborhood_displacement" if trusted else "unresolved_center",
                }
                event["derived"] = derived
                item = candidates.setdefault(address, {
                    "capture": path.name, "pid": start["pid"], "address": hx(address),
                    "type": "float32_interpretation", "semantic": "candidate",
                    "first_change_at_utc": utc(at), "last_change_at_utc": utc(at),
                    "first_before": before, "last_recorded": after,
                    "minimum_recorded": min(before, after), "maximum_recorded": max(before, after),
                    "monitor_summary_minimum": before, "monitor_summary_maximum": before,
                    "changes": 0, "increases": 0, "decreases": 0,
                    "cpp_displacements": set(), "python_displacements": set(),
                    "unresolved_events": 0, "monitor_centers": set(),
                    "is_value_at_capture_end": False,
                })
                item["changes"] += 1
                item["increases" if after > before else "decreases"] += 1
                item["last_change_at_utc"], item["last_recorded"] = utc(at), after
                item["minimum_recorded"] = min(item["minimum_recorded"], before, after)
                item["maximum_recorded"] = max(item["maximum_recorded"], before, after)
                item["monitor_summary_minimum"] = min(item["monitor_summary_minimum"], after)
                item["monitor_summary_maximum"] = max(item["monitor_summary_maximum"], after)
                item["monitor_centers"].add(hx(center))
                if cpp is not None:
                    item["cpp_displacements"].add(cpp)
                if py is not None:
                    item["python_displacements"].add(py)
                item["unresolved_events"] += not trusted
            elif kind == "summary":
                if summary is not None:
                    raise ValueError("mais de um summary")
                summary = raw
            kinds[kind] += 1
            events.append(event)
        except (KeyError, TypeError, ValueError) as exc:
            raise ValueError(f"{path.name}:{line_number}: {exc}") from exc
    if start is None:
        raise ValueError(f"Captura vazia: {path}")
    for item in candidates.values():
        for key in ("cpp_displacements", "python_displacements", "monitor_centers"):
            item[key] = sorted(item[key])
    if summary:
        retained = {integer(row["address"]): row for row in summary["candidates"]}
        if set(retained) != set(candidates):
            raise ValueError(f"{path.name}: summary e eventos tem candidatos diferentes")
        for address, item in candidates.items():
            row = retained[address]
            pairs = {"changes": "changes", "increases": "increases", "decreases": "decreases",
                     "monitor_summary_minimum": "minimum", "monitor_summary_maximum": "maximum", "last_recorded": "last"}
            if any(item[a] != row[b] for a, b in pairs.items()):
                raise ValueError(f"{path.name}: summary divergente para {address:#x}")
    money = [e for e in events if e["kind"] == "money"]
    valid_money = [e for e in money if all(row[3] is not None and not row[4] for row in e["rows"])]
    relation_counts = collections.Counter(
        str(e["derived"]["relations"]["variable_equals_fixed_plus_race"]) for e in money)
    return {
        "source": source_info(path), "capture": path.name, "pid": start["pid"],
        "base": start["base"], "config": start["config"],
        "started_at_utc": utc(start["at"]), "last_event_at_utc": utc(events[-1]["at"]),
        "complete": summary is not None, "event_counts": dict(kinds),
        "sample_counts": summary["counts"] if summary else None,
        "summary_verified_against_events": summary is not None,
        "sum_relation_counts": dict(relation_counts),
        "last_valid_money": valid_money[-1] if valid_money else None,
        "last_money": money[-1] if money else None,
        "candidates": [candidates[key] for key in sorted(candidates)], "events": events,
    }


def load_data_evidence(path):
    evidence = read_json(path)
    links = {r["type"]: r for r in evidence["post_capture_analysis"]["classinfo_links"]}
    anchors = {r["type"]: r for r in evidence["anchors"]}
    fields = []
    names = {"RoadSpeedMPH": "data_road_speed_mph", "NitrousAmount": "data_nitrous_amount",
             "CurrentSpeed": "data_current_speed", "MaxHealth": "data_max_health"}
    for candidate in evidence["candidates"]:
        kind = candidate["type"]
        link = links[kind]
        if integer(link["pointer_at_0x20_value"]) != integer(candidate["address"]):
            raise ValueError("Objeto Data nao coincide com ponteiro ClassInfo+20 registrado")
        if not link["candidate_and_vtable_match_retained_bytes"] or not anchors[kind]["verified"]:
            raise ValueError("Identidade Data sem verificacao registrada")
        for field in candidate["fields"]:
            offset = integer(field["offset"])
            matching = [f for f in anchors[kind]["fields"] if f["name"] == field["name"] and f["offset"] == offset]
            if len(matching) != 1 or struct.unpack("<f", bytes.fromhex(field["raw"]))[0] != field["float32"]:
                raise ValueError("Campo Data nao coincide com layout/bytes retidos")
            fields.append({
                "id": names[field["name"]], "label": f"Data {field['name']}",
                "object_type": kind, "root_rva": integer(link["classinfo_rva"]) + 0x20,
                "offsets": [offset], "historical_object": candidate["address"],
                "historical_address": hx(integer(candidate["address"]) + offset),
                "historical_value": field["float32"], "type": "float32", "semantic": "data_layout",
                "captured_between_utc": [evidence["started_utc"], evidence["finished_utc"]],
                "active_player_confirmed": False,
                "provenance": f"docs/{path.name}; {kind}; ClassInfo+0x20 e bytes retidos",
            })
    return {"source": source_info(path), "fields": fields, "anchors": evidence["anchors"],
            "classinfo_links": list(links.values()),
            "static_next_probe_anchors": evidence["post_capture_analysis"]["static_next_probe_anchors"]}


def make_catalog(captures, data):
    config = captures[0]["config"]
    for capture in captures:
        if any(capture["config"][key] != config[key] for key in ("process", "sha256", "image_size", "root_rva", "prefix", "fields")):
            raise ValueError("Capturas de builds ou configuracoes diferentes precisam de catalogos separados")
    prefix = config["prefix"]
    if not prefix or prefix[-1] != 0:
        raise ValueError("Convencao de prefixo C++/Python inesperada; revisar fonte do monitor")
    cpp_prefix, fields = prefix[:-1], config["fields"]
    target = {key: str(config[key]) for key in ("process", "sha256", "image_size")}
    target["image_size"] = hx(config["image_size"])
    target["interval_ms"] = str(config.get("interval_ms", 250))
    target["provenance"] = f"NFS14.exe x64 1.4.0.0; capturas de {DATE}; derivacao offline auditada"
    definitions = []
    def add(fid, label, group, value_type, root, offsets, semantic, enabled, writable, reason, provenance, **extra):
        definitions.append(dict(id=fid, label=label, group=group, type=value_type,
            root_rva=hx(root) if root is not None else "not_defined",
            offsets=",".join(hx(v) for v in offsets) if offsets is not None else "not_defined",
            semantic=semantic, enabled=str(enabled).lower(), writable=str(writable).lower(),
            reason=reason, provenance=provenance, **extra))
    root = config["root_rva"]
    provenance = f"docs/runtime_fields_20261210_*.jsonl; docs/pointer_trace_20261210_182055.json; {DATE}"
    for fid, label, mode, field in (
        ("money_fixed", "Saldo fixo C++", "C++", "Saldo garagem"),
        ("money_variable", "Saldo variavel C++ / alias Python", "C++", "Copia HUD"),
        ("money_race", "Dinheiro da corrida Python", "Python", "Corrida"),
        ("money_race_copy", "Copia da corrida Python", "Python", "Copia HUD"),
        ("money_aux_cpp", "Auxiliar C++ +6D8 (papel desconhecido)", "C++", "Corrida"),
    ):
        writable = fid != "money_aux_cpp"
        add(fid, label, "dinheiro", "int32", root,
            (cpp_prefix if mode == "C++" else prefix) + [fields[field]],
            "observed_money" if writable else "candidate", True, writable,
            "Observado em runtime; escrita individual nao garante persistencia" if writable else "Papel monetario nao confirmado; somente leitura",
            provenance, **({"write_mode": mode, "write_field": field} if writable else {}))
    for item in data["fields"]:
        add(item["id"], item["label"], "data", "float32", item["root_rva"], item["offsets"],
            "data_layout", True, False, "Objeto Data registrado; nao representa estado atual do jogador", item["provenance"])
    for fid, label, recipe in (
        ("vehicle_health", "Vida atual do jogador", "Vincular Client/Server Health ao veiculo do jogador e correlacionar dano/reparo"),
        ("vehicle_nitro", "Nitro efetivo do jogador", "Vincular entidade do jogador e correlacionar acionamento/recarga do nitro"),
        ("vehicle_speed", "Velocidade atual do jogador", "Vincular entidade do jogador e correlacionar velocimetro/parada"),
    ):
        add(fid, label, "veiculo", "float32", None, None, "not_confirmed", False, False,
            f"Cadeia e semantica nao definidas. {recipe}", "docs/INSTANCIAS_TELEMETRIA_2026-12-10.md")
    by_offset = collections.defaultdict(list)
    for capture in captures:
        for candidate in capture["candidates"]:
            if len(candidate["cpp_displacements"]) == 1 and candidate["unresolved_events"] == 0:
                by_offset[candidate["cpp_displacements"][0]].append(candidate)
    for offset, candidates in sorted(by_offset.items()):
        fid = f"candidate_cpp_{'n' if offset < 0 else 'p'}{abs(offset):04x}"
        add(fid, f"Candidato C{offset:+#x}", "candidatos", "float32", root, cpp_prefix + [offset],
            "candidate", True, False,
            "Deslocamento de vizinhanca derivado; layout, vida, nitro e velocidade nao confirmados",
            "; ".join(sorted({f"docs/{c['capture']}" for c in candidates})))
    parser = configparser.ConfigParser(interpolation=None)
    parser["target"] = target
    for definition in definitions:
        parser[f"field:{definition['id']}"] = {k: str(v) for k, v in definition.items() if k != "id"}
    stream = io.StringIO()
    stream.write("; Gerado por tools/export_telemetry_history.py; fontes e horarios no JSON consolidado.\n")
    stream.write("; cur=M+root_rva; para cada offset: cur=read_u64(cur)+offset; ler valor final.\n")
    stream.write("; not_defined difere de zero; C e P exigem desreferencias distintas.\n\n")
    parser.write(stream)
    text = stream.getvalue()
    text.encode("ascii")
    return {"target": target, "fields": definitions}, text


def csv_text(rows, columns):
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=columns, extrasaction="ignore")
    writer.writeheader()
    for row in rows:
        writer.writerow({k: json.dumps(v, ensure_ascii=False) if isinstance(v, (list, dict)) else v for k, v in row.items()})
    return stream.getvalue()


def write_text(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")
    LOG.info("Gravado %s (%d bytes)", path, path.stat().st_size)


def export(source_dir, output_dir, catalog_path):
    paths = sorted(source_dir.glob("runtime_fields_20261210_*.jsonl"))
    if not paths:
        raise ValueError(f"Nenhuma captura encontrada em {source_dir}")
    captures = [load_capture(path) for path in paths]
    data = load_data_evidence(source_dir / f"INSTANCIAS_TELEMETRIA_{DATE}.evidencia.json")
    catalog, ini = make_catalog(captures, data)
    candidates = [row for cap in captures for row in cap["candidates"]]
    floats, money = [], []
    for cap in captures:
        for event in cap["events"]:
            if event["kind"] == "float_change":
                floats.append(dict(capture=cap["capture"], pid=cap["pid"], source_line=event["source_line"],
                    at=event["at"], at_utc=event["at_utc"], address=event["address"], before=event["before"],
                    value=event["value"], offset_from_center=event["offset_from_center"], **event["derived"]))
            elif event["kind"] == "money":
                money.extend(dict(capture=cap["capture"], pid=cap["pid"], source_line=event["source_line"],
                    at=event["at"], at_utc=event["at_utc"], **row,
                    **event["derived"]["relations"]) for row in event["derived"]["rows"])
    totals = {
        "captures": len(captures), "samples": sum((c["sample_counts"] or {}).get("samples", 0) for c in captures),
        "float_change_events": len(floats), "money_records": sum(c["event_counts"].get("money", 0) for c in captures),
        "money_rows": len(money), "candidate_records_per_capture": len(candidates),
        "unique_pid_address_pairs": len({(c["pid"], c["address"]) for c in candidates}),
        "unique_cpp_displacements": len({o for c in candidates for o in c["cpp_displacements"]}),
        "catalog_fields": len(catalog["fields"]), "unknown_disabled_fields": 3,
    }
    trace_path = source_dir / "pointer_trace_20261210_182055.json"
    pointer_trace = {"source": source_info(trace_path), "recorded": read_json(trace_path)}
    consolidated = {"schema": "nfs14-telemetry-history-v1", "generated_at_utc": datetime.now(timezone.utc).isoformat(),
        "read_process_memory": False, "historical_only": True, "totals": totals,
        "limitations": LIMITATIONS, "catalog": catalog, "pointer_trace": pointer_trace,
        "data_evidence": data, "captures": captures}
    stem = f"telemetria_consolidada_{DATE}"
    write_text(output_dir / f"{stem}.json", json.dumps(consolidated, ensure_ascii=False, indent=2, allow_nan=False) + "\n")
    write_text(catalog_path, ini)
    for suffix, rows, columns in (
        ("floats", floats, ["capture", "pid", "source_line", "at", "at_utc", "address", "before", "value",
            "offset_from_center", "monitor_center", "monitor_center_modes", "cpp_displacement", "cpp_displacement_hex",
            "python_displacement", "python_displacement_hex", "context_at", "context_age_seconds", "context_objects", "qualification"]),
        ("dinheiro", money, ["capture", "pid", "source_line", "at", "at_utc", "id", "mode", "field", "address",
            "value_int32", "error", "variable_equals_fixed_plus_race", "race_copy_equals_race", "cpp_variable_equals_python_alias"]),
        ("candidatos", candidates, list(candidates[0]) if candidates else ["capture", "pid", "address"]),
    ):
        write_text(output_dir / f"telemetria_{suffix}_{DATE}.csv", csv_text(rows, columns))
    lines = [f"# Telemetria consolidada — {DATE}", "", "Historicos completos, sem nova leitura de processo.", "",
        f"{totals['samples']} amostras; {len(floats)} mudancas float; {totals['money_records']} registros monetarios ({len(money)} linhas).",
        f"{totals['unique_pid_address_pairs']} pares PID/VA e {totals['unique_cpp_displacements']} deslocamentos relativos a C; agrupamento por deslocamento nao prova o mesmo campo entre execucoes.", "",
        "| Captura | PID | Amostras | Floats variaveis | Mudancas | Dinheiro | Soma confere |",
        "|---|---:|---:|---:|---:|---:|---:|"]
    for cap in captures:
        lines.append(f"| {cap['capture']} | {cap['pid']} | {(cap['sample_counts'] or {}).get('samples', 'incompleta')} | {len(cap['candidates'])} | {cap['event_counts'].get('float_change', 0)} | {cap['event_counts'].get('money', 0)} | {cap['sum_relation_counts'].get('True', 0)} |")
    lines.extend(["", "## Cadeia e valores intermediarios", "", "D(x) = uint64 lido; M = base do modulo. Valores abaixo pertencem exclusivamente ao PID e horario registrados no JSON de origem.", "",
                  "| Slot lido | Ponteiro observado | Offset aplicado | Proximo endereco |", "|---|---|---|---|"])
    for row in pointer_trace["recorded"]["trace"]:
        lines.append(f"| {row['read_at']} | {row['pointer']} | {row['offset']} | {row['next']} |")
    lines.extend(["", "C++ usa C+campo; Python usa D(C)+campo. O catalogo resolve cada salto de verdade.", "", "## Ultimo dinheiro valido por captura", "",
                  "| Captura | UTC | Fixo | Variavel | Corrida | Copia | Auxiliar C++ |", "|---|---|---:|---:|---:|---:|---:|"])
    for cap in captures:
        last = cap["last_valid_money"]
        if last:
            v = {r["id"]: r["value_int32"] for r in last["derived"]["rows"]}
            lines.append(f"| {cap['capture']} | {last['at_utc']} | {v['money_fixed']} | {v['money_variable']} | {v['money_race']} | {v['money_race_copy']} | {v['money_aux_cpp']} |")
    lines.extend(["", "## Limites", ""] + [f"- {text}" for text in LIMITATIONS])
    lines.extend(["", "## Arquivos", "", f"- `{stem}.json`: todos os eventos, valores anteriores/novos, erros, horarios, proveniencia, Data e ponteiros.",
        f"- `telemetria_floats_{DATE}.csv`: um registro por mudanca, com offsets C/P separados.",
        f"- `telemetria_dinheiro_{DATE}.csv`: todas as linhas int32, inclusive indisponiveis.",
        f"- `telemetria_candidatos_{DATE}.csv`: estatisticas por captura/VA; ultimo registrado nao significa valor ao fechar.",
        "- `telemetry_catalog.ini`: contrato comum da DLL b2v10 e da interface Python; somente quatro IDs monetarios permitem escrita.", ""])
    write_text(output_dir / f"{stem}.md", "\n".join(lines))
    LOG.info("Consolidacao: %s", json.dumps(totals, ensure_ascii=False))
    return consolidated


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", type=Path, default=PROJECT / "docs")
    parser.add_argument("--output-dir", type=Path, default=PROJECT / "offsets")
    parser.add_argument("--catalog", type=Path, default=PROJECT / "offsets" / "telemetry_catalog.ini")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()
    logging.basicConfig(level=logging.DEBUG if args.verbose else logging.INFO, format="%(levelname)s %(message)s")
    try:
        result = export(args.source_dir, args.output_dir, args.catalog)
        return 0 if all(cap["complete"] for cap in result["captures"]) else 2
    except (OSError, ValueError, KeyError, TypeError) as exc:
        LOG.error("Exportacao falhou: %s", exc, exc_info=args.verbose)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
