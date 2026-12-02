# Slides

## 1. ThermoFish

Monitor de temperatura para a peixaria Atacarejo do Peixe
Sistemas Operacionais — AED2 · Emanuel Filipy e Matheus Caetano · 03/12/2026

## 2. O problema

- Peixe congelado: entre -24 °C e -18 °C
- Riscos: compressor, porta aberta, queda de energia
- Sem aviso, a perda só aparece quando é tarde
- Sem registro confiável, não se sabe o que aconteceu

## 3. A solução

- Sensor + Arduino/ESP32 por USB Serial (aqui, simulado)
- Aplicativo em C11 com Win32 API, sem bibliotecas externas
- Alarme sonoro, histórico de 4 dias, relatório e verificação

## 4. Arquitetura

- Dispositivo ou simulador → transporte comum (COM ou Named Pipe)
- Thread leitora → fila circular → thread principal
- Processo separado para o alarme
- Histórico diário com hash encadeado

## 5. Chamadas de sistema

- Dispositivo: `CreateFile`, `ReadFile`/`WriteFile` OVERLAPPED, `SetCommState`
- Concorrência: `CreateThread`, `CreateEvent`, `WaitForMultipleObjects`, `CRITICAL_SECTION`
- Processos: `CreateProcess`, `CreatePipe`, `TerminateProcess`
- Arquivos: `FlushFileBuffers`, `MapViewOfFile`, `FindFirstFile`, `DeleteFile`
- Sinais: `SetConsoleCtrlHandler`

## 6. Alarmes e queda de energia

- NORMAL → ATENCAO → ALARME (tolerância de 300 s, histerese de 0,5 °C)
- QUEDA_ENERGIA e SEM_SINAL: imediatos
- Optoacoplador na tomada do freezer; placa em bateria
- Se o app morre, o pipe se rompe e o alarme sai sozinho

## 7. Histórico com integridade

- Cada linha guarda o hash da anterior (SHA-256 feito do zero)
- Detecta alteração, remoção ou troca no meio do arquivo
- Não detecta truncar o fim, apagar o arquivo ou refazer todos os hashes: não há chave
- Futuro: HMAC e/ou último hash guardado fora da máquina

## 8. Conclusão

- Testes automáticos e cinco cenários de ponta a ponta (docs/testes.md)
- Limitações: sem placa física, sem COM real, só Windows
- Uso de IA documentado (docs/prompts.md)
