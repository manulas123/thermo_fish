#ifndef THERMOFISH_TESTE_H
#define THERMOFISH_TESTE_H

/* Runner mínimo: cada teste é uma função que chama VERIFICAR. */
void teste_verificar(int ok, const char *expressao, const char *arquivo, int linha);
void teste_executar(const char *nome, void (*f)(void));

#define VERIFICAR(e) teste_verificar((e) ? 1 : 0, #e, __FILE__, __LINE__)
#define TESTE(f) teste_executar(#f, f)

void testes_protocolo(void);
void testes_alerta(void);
void testes_sha256(void);
void testes_historico(void);

#endif
