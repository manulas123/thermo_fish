# Alertas

```
            fora da faixa                fora por mais que a tolerancia
 +--------+ -------------> +---------+ -------------------------> +--------+
 | NORMAL |                | ATENCAO |                            | ALARME |
 +--------+ <------------- +---------+                            +--------+
     ^       0,5 C dentro da faixa                                     |
     +-----------------------------------------------------------------+
                          0,5 C dentro da faixa

 De qualquer estado, na hora e sem tolerancia:
   PWR,LOST ou energia=0     -> QUEDA_ENERGIA
   5 s sem DATA (watchdog)   -> SEM_SINAL
 Quando a causa some, volta ao estado termico do momento.
```

- Faixa padrão: -24 a -18 °C, limites incluídos. Tolerância padrão: 300 s (`--tolerancia`).
- **Histerese:** só volta a NORMAL entre min + 0,5 e max - 0,5. Entre isso e o limite, mantém o estado.
- A contagem da tolerância começa ao entrar em ATENCAO e só zera ao voltar a NORMAL.
- **Prioridade:** QUEDA_ENERGIA > SEM_SINAL > estado térmico.
- Soam: ALARME, QUEDA_ENERGIA e SEM_SINAL. A tecla A silencia até o estado mudar ou surgir outra causa
  (energia, sinal ou temperatura), mesmo que o estado mostrado continue igual.

## Processo de alarme

`thermofish.exe` cria `alarm.exe` (`CreateProcess`) com o stdin ligado a um pipe anônimo (`CreatePipe`) e
envia `START,<motivo>`, `STOP` e `QUIT`. Não há órfão possível em dois casos: saída normal (QUIT, 2 s de
espera, `TerminateProcess` como último recurso) e morte do pai (o pipe se rompe e o filho sai sozinho).
Se a janela do alarme for fechada com o alarme ativo, o pai cria outra em até 5 s. O dispositivo também recebe
`ALARM,ON` / `ALARM,OFF`.

## Integridade do histórico e seu limite

Cada linha guarda o hash da anterior e o próprio SHA-256. Isso **detecta** alteração, remoção ou troca de
linhas no meio do arquivo.

**Não detecta** truncamento do final, exclusão de um arquivo inteiro nem recálculo de todos os hashes: não
há chave secreta, então quem altera o arquivo pode refazer a cadeia.

**Melhoria futura:** HMAC com chave e/ou guardar o último hash fora da máquina.
