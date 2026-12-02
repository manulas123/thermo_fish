/* Executa todos os testes; o código de saída é 0 só se todos passarem. */
#include <stdio.h>

#include "teste.h"

static int passaram, falharam, falhas_do_teste;

void teste_verificar(int ok, const char *expressao, const char *arquivo, int linha)
{
    if (!ok) {
        falhas_do_teste++;
        printf("    falhou: %s (%s:%d)\n", expressao, arquivo, linha);
    }
}

void teste_executar(const char *nome, void (*f)(void))
{
    falhas_do_teste = 0;
    f();
    printf("%s %s\n", falhas_do_teste == 0 ? "[ OK ]" : "[FALHA]", nome);
    if (falhas_do_teste == 0) passaram++;
    else falharam++;
}

int main(void)
{
    testes_protocolo();
    testes_alerta();
    testes_sha256();
    testes_historico();
    printf("\n%d testes: %d passaram, %d falharam\n", passaram + falharam, passaram, falharam);
    return falharam == 0 ? 0 : 1;
}
