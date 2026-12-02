# Testes

Executados em 02/12/2026, Windows 11, gcc 16.2.0 (MSYS2 UCRT64).

## Automáticos: `mingw32-make test` ou `.\build.bat test`

Resultado: **29 testes, 29 passaram, 0 falharam.**

| Caso | Entrada | Esperado | Obtido |
|---|---|---|---|
| protocolo_checksum | `PING` | `PING*10`, valida e recupera o corpo | passou |
| protocolo_linha_corrompida | checksum errado, byte trocado, hex inválido, sem `*HH`, vazia | recusadas | passou |
| protocolo_linha_fragmentada | `PING*10` em 3 pedaços, 2 linhas seguidas, linhas vazias | linhas remontadas; vazias ignoradas | passou |
| protocolo_linha_longa | 300 bytes sem quebra e depois `PING*10` | longa inválida; a seguinte é aceita | passou |
| protocolo_data | `DATA` válido, `nan`, -127, campo faltando, bit 2, campo sobrando | só o válido é aceito | passou |
| protocolo_outras_mensagens | PWR, ACK, ERR, RANGE e variantes inválidas | interpretadas / recusadas | passou |
| estado_limites_sao_normais | -18,0 e -24,0 | NORMAL | passou |
| estado_porta_aberta_nao_alarma | -15 por 60 s, depois -20 | ATENCAO e NORMAL, sem alarme | passou |
| estado_alarme_apos_tolerancia | -17 por 300 s e por 300,001 s | ATENCAO; depois ALARME | passou |
| estado_frio_demais_tambem_alarma | -25 além da tolerância | ALARME | passou |
| estado_histerese | de ALARME para -18,4 e -18,5 | continua ALARME; depois NORMAL | passou |
| estado_oscilar_no_limite_alarma | -17,9 / -18,1 alternando por 302 s | ALARME | passou |
| estado_queda_energia_imediata | energia cai e volta | QUEDA_ENERGIA na hora; NORMAL | passou |
| estado_sem_sinal_e_prioridade | sem sinal; sem sinal e sem energia | SEM_SINAL; QUEDA_ENERGIA | passou |
| estado_causas_encobertas | energia cai; depois temperatura além da tolerância e perda de sinal | cada causa aparece; estado continua QUEDA_ENERGIA | passou |
| opcoes_padrao_e_invalidas | padrão, sem modo, número inválido, faixa invertida | padrão aceito; demais recusados | passou |
| sha256_vazio / sha256_abc / sha256_dois_blocos | vetores oficiais | hashes oficiais | passou (3) |
| historico_integro | 2 aberturas no mesmo dia, 12 linhas | íntegro | passou |
| historico_um_byte_alterado | cada byte do log alterado, um por vez | todos detectados | passou |
| historico_aponta_linha | -21.00 vira -11.00 na linha 4 | aponta `2026-12-02.log`, linha 4 | passou |
| historico_linha_interrompida | fragmento no fim do arquivo | detectado; descartado ao reabrir | passou |
| historico_segunda_instancia | abrir o mesmo dia duas vezes | 2ª abertura: ERROR_SHARING_VIOLATION | passou |
| retencao_quatro_dias | arquivos falsos de 28/11 a 05/12, hoje = 05/12 | ficam 01/12 a 05/12 | passou |
| retencao_arquivo_preso | log antigo aberto em outro programa | histórico abre, registra ERRO e apaga os demais | passou |
| virada_do_dia | registros às 23:59:59 e 00:00:01 | 2 arquivos íntegros | passou |
| lacuna_detectada | 120 s, 121 s e 1 dia após o último registro | sem lacuna; 121 s; 86400 s | passou |
| estatisticas_do_dia | log conhecido | mín -21, máx -15, 40 s fora, 1 alarme, 1 queda | passou |

## De ponta a ponta: `sim.exe` + `thermofish.exe`

| Caso | Entrada | Esperado | Obtido |
|---|---|---|---|
| Normal | `normal`, 10x, 10 s | nenhum alarme | nenhuma mudança de estado |
| Porta aberta | `porta-aberta`, 10x, tolerância 10 s | não alarma | NORMAL → ATENCAO → NORMAL (8 s) |
| Falha do compressor | `falha-compressor`, 10x, tolerância 10 s | alarma após 10 s | ATENCAO → ALARME após 10 s |
| Queda de energia | `queda-energia`, 10x | alarme imediato | QUEDA_ENERGIA no mesmo segundo do registro ENERGIA; NORMAL após a volta |
| Queda total | `queda-total`, 10x | SEM_SINAL 5 s após o silêncio | SEM_SINAL (8 s após o início; o sinal para aos 3 s) |
| Ruído serial | `ruido-serial`, 10x | linhas ruins descartadas e contadas | 7 inválidas contadas em 5 s, leituras normais |
| Reconexão | simulador trocado durante a execução | volta sozinho | "SINAL DE VOLTA" |
| Porta inexistente | `--port COM77` | erro legível, sem travar | erro 2 do Windows e SEM_SINAL |
| Ctrl+C | durante alarme | saída limpa | código 0, registro FIM gravado, nenhum `alarm.exe` restante |
| Pai morto à força | `TerminateProcess` com alarme ativo | sem órfão | `alarm.exe`: 1 antes, 0 depois |
| Teclas A, F, H, R, V, Q | console real | ação na tela, no log e no dispositivo | conferidas |
| Adulteração real | temperatura alterada em cópia do log | `--verify` acusa | "ADULTERADO ... linha 2", código 3 |
| Lacuna real | reabrir mais de 2 min depois | alerta e registro LACUNA | alerta exibido e LACUNA gravada |
| Causa nova após silenciar | queda de energia silenciada, depois perda de sinal | volta a soar | voltou, com registro no log |
| `alarm.exe` ausente | renomeado durante o teste | não encher o log | 1 registro |
| Histórico inutilizável | `--logs` apontando para um arquivo | avisa e monitora | avisou e monitorou |
| Vazamento de handles | 60 s, 10 conexões | estável | 67, 67, 67 |
| Demo | `demo\demo.bat` | menos de 2 min | 92 s, 24 linhas íntegras |

## Não testado

- Firmware em placa física (só compilado para Arduino Uno e ESP32 com `arduino-cli`).
- `transport_serial.c` com porta COM real.
- Som do `Beep` ouvido por uma pessoa.
- Virada do dia com o aplicativo aberto (só em teste unitário).
