# Uso de IA

- **Ferramenta:** Claude Code, no aplicativo desktop da Anthropic.
- **Modelo:** Claude Opus 5.5 (`claude-opus-5-5`) em todas as etapas. O Prompt 0 pedia o rótulo
  "Fable 5.2"; o registro foi corrigido para o modelo que de fato rodou.
- **Artefatos:** todos os prompts em [prompts.md](prompts.md), as decisões em [decisoes.md](decisoes.md),
  o plano em [plano.md](plano.md). Os commits feitos a partir da organização do projeto trazem a linha
  `Co-Authored-By: Claude Opus 5.5`.

## Como foi usada

- Requisitos, plano em etapas e regras de código vieram nos prompts e em `plano.md`; a IA executou as etapas 1 a 8
  de forma autônoma: código, testes, execução dos testes, documentação, commits e push.
- O código e os textos deste repositório foram gerados pela IA a partir desses prompts.
- A IA também instalou `mingw32-make` e Git e usou uma versão portátil do `arduino-cli`, fora do projeto.

## O que foi verificado automaticamente

Fatos registrados etapa por etapa em [prompts.md](prompts.md) e [testes.md](testes.md): compilação sem
warnings, testes automáticos, cenários de ponta a ponta, encerramento e integridade do histórico.

Problemas encontrados e corrigidos no caminho (exemplos):

| Etapa | Problema | Correção |
|---|---|---|
| 1 | Instalador do Arduino CLI exigia administrador | versão portátil |
| 2 | Código de ruído do simulador confuso | simplificado e testado de novo |
| 3 | Utilitário de teste herdou "ignorar Ctrl+C" e o app não saiu | app limpa o atributo ao iniciar |
| 4 | Teste de porta aberta curto demais para provar a volta a NORMAL | refeito com mais tempo |
| 5 | Compilação quebrada por edição via script | corrigida antes de avançar |
| 8 | Problemas achados na auditoria | [auditoria.md](auditoria.md) |

## Divisão informada pela dupla

- Emanuel Filipy: ideia, etapas 0 a 5 com ferramentas de IA, slides e publicação no GitHub.
- Matheus Caetano: etapas 6 a 8, testes e correção de erros, relatório e README.

Os slides e o relatório também foram redigidos pela IA, a pedido da dupla (Prompt 4).

## O que a dupla revisou e corrigiu

(preencher pela dupla, junto com os campos "Revisão da dupla" de [prompts.md](prompts.md))
