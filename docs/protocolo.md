# Protocolo serial ThermoFish

- **Meio:** USB Serial, 9600 baud, 8N1 (no simulador: Named Pipe `\\.\pipe\thermofish_sim`).
- **Codificação:** ASCII, uma mensagem por linha, terminada por `\n` (um `\r` antes é tolerado).
- **Formato:** `<corpo>*HH\n`. Linha (sem `\n`) com no máximo 95 caracteres.

## Checksum

`HH` é o XOR de todos os bytes de `<corpo>` (sem o `*`), em dois dígitos hexadecimais maiúsculos:

```
hh = 0
para cada byte b do corpo:  hh = hh XOR b
```

Exemplo: `PING` → 0x50 ^ 0x49 ^ 0x4E ^ 0x47 = 0x10 → linha `PING*10`.

Linhas com checksum inválido, sem checksum, longas demais ou com corpo malformado são
**descartadas e contadas**; nunca alteram o estado do sistema.

## Dispositivo → PC

| Corpo | Quando | Campos |
|---|---|---|
| `DATA,<ms>,<temp>,<alarme>,<porta>,<energia>` | a cada 1 s e em resposta a `GET` | `ms`: tempo desde o boot; `temp`: °C com 2 casas, de -55 a 125; `alarme`: 1 = buzzer ligado; `porta`: 1 = aberta; `energia`: 1 = presente |
| `PWR,LOST` / `PWR,OK` | imediatamente quando a energia da tomada cai / volta | |
| `PONG` | resposta a `PING` | |
| `ACK,<cmd>` | comando aceito | `ALARM` ou `RANGE` |
| `ERR,<motivo>` | comando recusado ou falha | `CHECKSUM`, `CMD`, `RANGE`, `SENSOR` |

Com o sensor em falha o dispositivo envia `ERR,SENSOR` **no lugar** de `DATA`. O PC só considera
`DATA` como sinal de vida, portanto um sensor quebrado também leva a SEM_SINAL.

## PC → dispositivo

| Corpo | Efeito | Resposta |
|---|---|---|
| `GET` | pede uma leitura | `DATA,...` |
| `PING` | teste de vida | `PONG` |
| `ALARM,ON` / `ALARM,OFF` | liga / desliga buzzer e LED | `ACK,ALARM` |
| `RANGE,<min>,<max>` | define a faixa ideal (LED pisca fora dela) | `ACK,RANGE` ou `ERR,RANGE` |
