# Auditoria final (Etapa 8)

Feita pela IA em 02/12/2026, no papel de quem corrige a AED2: leitura do código, `gcc -fanalyzer -Wshadow`,
reprodução dos defeitos e clone do zero seguindo só o README.

## Corrigidos

| Gravidade | Problema | Correção | Como foi conferido |
|---|---|---|---|
| Alta | Silenciar a queda de energia escondia alarmes seguintes (perda de sinal, temperatura) | causas de alarme separadas do estado mostrado; causa nova volta a soar | teste `estado_causas_encobertas` e execução: após silenciar, a perda de sinal voltou a soar |
| Alta | Falha do histórico na abertura (disco, permissão) impedia o monitoramento, ao contrário do que `decisoes.md` dizia | só outra instância ou nome longo demais impedem; no resto avisa e segue | pasta inválida: 4 avisos e monitoramento normal |
| Alta | Um log antigo aberto em outro programa impedia o aplicativo de iniciar | falha da retenção vira registro ERRO; os outros arquivos são apagados | reproduzido antes (erro 32); depois iniciou. Teste `retencao_arquivo_preso` |
| Média | Sem `alarm.exe`, nova tentativa a cada 250 ms: 18 erros em cerca de 4 s no log | tentativa a cada 5 s; erro registrado só quando muda | 1 registro de `alarm.exe` no mesmo teste |
| Média | `RANGE` era enviado ao abrir a porta, quando o Arduino está reiniciando (DTR) | faixa e alarme enviados no primeiro `DATA` | simulador recebeu `RANGE` e `ALARM` após conectar; não testado em placa |
| Média | Buzzer do dispositivo podia ficar ligado se o app abrisse depois da volta da energia | `ALARM,OFF` na sincronização | simulador recebeu `ALARM,OFF` |
| Média | Sensor em falha gravaria um ERRO por segundo | no máximo um a cada 30 s | leitura do código |
| Baixa | Contador de eventos descartados nunca usado (código morto) | gravado como ERRO quando muda | leitura do código |
| Baixa | `alarm.exe` perdia mensagens de erro e não fechava o handle da thread | `SetStdHandle` para o próprio console; `CloseHandle` | compilação e cenários |
| Baixa | Limitação "ESP32 não compilado" | compilado com `arduino-cli` (esp32 4.0.0) | 304305 bytes de flash (23%); continua sem teste em placa |

## Verificados, sem problema

- **Handles:** 60 s com 10 conexões sucessivas: 67 handles aos 15, 35 e 55 s, sem crescimento.
- **Corridas:** fila e contadores sob `CRITICAL_SECTION`; handle do transporte trocado só sob trava;
  histórico, estado e tela usados só pela thread principal.
- **Compilação:** sem warnings com `-Wall -Wextra -Wpedantic -Werror`.
- **`-fanalyzer`:** um aviso, em `hist_proxima_linha` (ponteiro nulo em `memchr`). Falso positivo: com
  ponteiro nulo o tamanho é 0 e a função retorna antes. Com `-Wformat-truncation=2` há avisos para números
  de 300 dígitos, impossíveis porque a temperatura é limitada a -55..125.
- **Clone do zero:** resultado registrado na Etapa 8 de [prompts.md](prompts.md).
- **Limitações do README:** conferidas com "Não testado" de [testes.md](testes.md); as duas listas batem.

## Aceitos, não corrigidos

| Gravidade | Problema | Por quê |
|---|---|---|
| Média | Hash sem chave (ver [alertas.md](alertas.md)) | melhoria futura; documentado |
| Baixa | Driver serial que não conclua um I/O cancelado pode travar o encerramento | não reproduzível sem placa; a espera é necessária para não liberar memória em uso pelo kernel |
| Baixa | Relatório limita a lista de ocorrências a cerca de 96 KB | muito além do uso normal em 4 dias |
| Baixa | `alarm.exe` fechado pelo usuário pode levar até 5 s para voltar | consequência do limite de tentativas |
