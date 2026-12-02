# Roteiro do vídeo (4:50, limite 5:00)

Slides: [apresentacao/slides-video.html](../apresentacao/slides-video.html) (9 slides; a seta avança).
As falas são um guia: digam com as próprias palavras, no mesmo tamanho.
Nos slides de código (4, 5 e 6), o primeiro avanço acende o primeiro destaque, ao entrar no slide.

| Tempo | Quem | Na tela | Passagens |
|---|---|---|---|
| 0:00–0:20 | Emanuel | slide 1 | capa |
| 0:20–1:10 | Emanuel | vídeo dos freezers e da câmara fria | gravado no local |
| 1:10–1:35 | Emanuel | slide 2 | solução |
| 1:35–1:55 | Matheus | slide 3 | arquitetura |
| 1:55–2:20 | Matheus | slide 4 | código: espera (3 avanços) |
| 2:20–2:45 | Matheus | slide 5 | código: alarme (3 avanços) |
| 2:45–3:10 | Matheus | slide 6 | código: histórico (3 avanços) |
| 3:10–3:50 | Matheus | gravação da tela do programa | queda de energia |
| 3:50–4:10 | Matheus | slide 7 | adulterar ao vivo |
| 4:10–4:35 | Matheus | slide 8 | resultados, limites e IA |
| 4:35–4:50 | Emanuel | slide 9 | fechamento |

## Falas

### 0:00 Emanuel, slide 1

> Oi, eu sou o Emanuel Filipy e faço dupla com o Matheus Caetano. Este é o ThermoFish, nosso trabalho de
> Sistemas Operacionais: um sistema de segurança para freezers de peixaria.

### 0:20 Emanuel, vídeo no local

Três tomadas: os freezers (15 s), a câmara fria e a porta (20 s), o termômetro ou painel (15 s).

> Este é o problema real. Aqui no Atacarejo do Peixe, o pescado precisa ficar entre menos vinte e quatro e
> menos dezoito graus. *(câmara fria)* Abrir a porta é normal: a temperatura sobe um pouco e volta. Mas, se o
> compressor falha ou a energia cai de madrugada, ninguém está aqui para ver. *(painel)* Quando alguém
> percebe, o produto pode já estar perdido. E ninguém sabe dizer a que horas começou nem quanto tempo durou.

### 1:10 Emanuel, slide 2

> Nossa ideia: um sensor no freezer, ligado ao computador. O programa mostra a temperatura, tolera a porta
> aberta, alarma na hora se faltar energia e guarda quatro dias de histórico. Como não temos a placa, usamos
> um simulador. O Matheus mostra como funciona.

### 1:35 Matheus, slide 3

> Eu sou o Matheus. O programa é em C, com a Win32 API. Uma thread só lê o dispositivo e põe os dados numa
> fila protegida. A thread principal decide, grava o histórico e aciona o alarme, que é outro processo.

### 1:55 Matheus, slide 4

> Este é o coração. O WaitForMultipleObjects dorme até chegar um dado, uma tecla ou um pedido de parada.
> *(avança)* Ao acordar, esvazia a fila e o teclado. *(avança)* Depois confere o watchdog e redesenha a tela.
> Nada fica girando e gastando processador.

### 2:20 Matheus, slide 5

> O alarme nasce com CreateProcess. *(avança)* Antes, criamos um pipe. *(avança)* O filho não herda a ponta de escrita.
> Por isso, se o programa principal morrer, o pipe se rompe e o alarme sai sozinho. Nunca fica órfão.

### 2:45 Matheus, slide 6

> No histórico, cada linha leva o hash SHA-256 da anterior. *(avança)* O FlushFileBuffers obriga o registro a
> ir para o disco antes de seguir, para resistir a uma queda de energia. *(avança)* E o hash novo entra na
> próxima linha.

### 3:10 Matheus, gravação da tela

> Na prática: a temperatura está normal. Agora o simulador corta a energia. O alarme é imediato: a janela
> pisca e toca. *(tecla A)* Posso silenciar, mas, se surgir outro problema, ele volta a soar. A energia volta,
> e o estado volta para normal sozinho. *(tecla V)* Com a tecla V, o programa confere a integridade do
> histórico.

### 3:50 Matheus, slide 7

> E se alguém alterar o registro? *(apaga um caractere em "dados")* A verificação aponta a linha. O limite:
> sem chave secreta, quem recalcular tudo passa. *(clica em Recalcular)* O próximo passo é usar HMAC.

### 4:10 Matheus, slide 8

> Os vinte e nove testes passaram, sem nenhum aviso do compilador. Não testamos em placa física nem em porta
> serial real. Código e textos foram gerados com o Claude Code, a partir dos nossos prompts, e tudo está
> registrado no repositório.

### 4:35 Emanuel, slide 9

> Com o ThermoFish, o freezer avisa na hora e o sistema mostra o que aconteceu. Obrigado!

## Como gravar a demonstração

Abra dois terminais na pasta do projeto, com o volume ligado. No primeiro:

```powershell
.\build\sim.exe --scenario queda-energia --speed 5 --duracao 60
```

No segundo, logo depois:

```powershell
.\build\thermofish.exe --sim --tolerancia 60 --logs logs\video
```

A energia cai aos 6 s e volta aos 30 s. Aperte **A** por volta dos 18 s e **V** depois da volta, por volta
dos 33 s. Corte a gravação em 40 s. O simulador para aos 60 s: feche com **Q** antes disso.

## Antes de gravar

- Peça autorização para filmar no local e evite mostrar clientes ou preços.
- Se os freezers fizerem barulho, grave a voz depois, por cima das imagens.
- Grave por blocos e junte na edição: um erro não obriga a refazer tudo.
- Se passar de 5:00, corte primeiro o slide 6 e depois a fala de `A` na demonstração.
- Na parte do slide 8, quem disser que conferiu algo deve ter conferido de fato.
