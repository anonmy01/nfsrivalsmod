# Instruções para agentes neste projeto

## Continuidade entre chats

Leia `MEMORIA.md` nesta pasta ao retomar o projeto. Comece por “Próxima retomada”. Responda em português do Brasil. Depois de mudanças relevantes, mantenha esse arquivo atualizado com data, decisões, evidências, pendências, versão instalada e backup quando aplicável. Confira as informações no disco antes de assumir que o estado continua igual.

## Continuidade entre computadores

O pedido de 15/12/2026 inclui manter `anonmy01/nfsrivalsmod` privado atualizado a cada entrega solicitada. Consulte a seção “Publicação no GitHub” da memória. Confira as alterações remotas antes de editar e preserve as mudanças dos dois computadores. Inclua fontes, testes e documentação pertinentes. Atualize os arquivos de instalação ao entregar uma nova versão. Confirme o envio e informe o que ficou pendente. A lista de ideias continua sendo apenas contexto.

## Objetivo da LAN nativa

Priorizar o multiplayer original AllDrive e veículos nativos do jogo, sem usar o EA App nem em segundo plano. Exigir evidência de busca nativa nos dois PCs e comprovação separada dos modelos sem overlay. Manter a LAN clássica como recurso independente. Consulte docs/LAN_NATIVA.md antes de avançar.

## Notas de atualização

A cada publicação, escreva uma nota em português no início de CHANGELOG.md na raiz do repositório publicado. Inclua versão, data, mudanças percebidas pelo jogador e instruções de atualização quando necessárias. Preserve as notas anteriores, destaque as novidades no README e use o resumo na tag anotada. Evite listas de commits e seções vazias.

## Regra para subagentes

Ao criar qualquer subagente para este projeto, omita sempre os campos `model` e `provider`. Deixe que o subagente herde a rota de modelo da sessão principal.

A sessão pode aceitar subagentes somente na mesma rota do agente principal. Informar um provedor ou modelo diferente pode causar o erro `child LLM route is not allowed for this Session`.

Se for necessário escolher uma rota explicitamente, use somente a rota exata da sessão principal: `xingchi1` / `gpt-6.3-astra`. Nunca use `openai` como provedor de subagente.

Os demais campos — `name`, `description`, `prompt`, `reasoning_effort` e `cwd` — podem ser preenchidos normalmente.

## Encerramento de subagentes

Ao delegar, defina um escopo claro e peça que o subagente retorne uma síntese final assim que cumprir o objetivo. Se encontrar um bloqueio, erro ou falta de evidência que impeça a conclusão, deve reportar isso imediatamente como resultado final, sem aguardar indefinidamente nem ampliar o escopo por conta própria.

O agente principal deve acompanhar as tarefas delegadas e encerrar a delegação assim que o resultado necessário chegar. Não manter subagentes ativos após a conclusão nem reativar subagentes já inativos sem uma nova tarefa necessária.
