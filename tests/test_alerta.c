/* Máquina de estados com tempo simulado (milissegundos passados à mão). */
#include "alerta.h"
#include "opcoes.h"
#include "teste.h"

static Alerta novo(void)
{
    Alerta a;
    alerta_iniciar(&a, -24.0, -18.0, 300);
    return a;
}

static void estado_limites_sao_normais(void)
{
    Alerta a = novo();
    alerta_temperatura(&a, -18.0, 0);
    VERIFICAR(alerta_estado(&a) == EST_NORMAL);
    alerta_temperatura(&a, -24.0, 1000);
    VERIFICAR(alerta_estado(&a) == EST_NORMAL);
}

static void estado_porta_aberta_nao_alarma(void)
{
    Alerta a = novo();
    alerta_temperatura(&a, -15.0, 1000);
    VERIFICAR(alerta_estado(&a) == EST_ATENCAO);
    alerta_temperatura(&a, -15.0, 61000);
    VERIFICAR(alerta_estado(&a) == EST_ATENCAO && !alerta_soando(alerta_estado(&a)));
    alerta_temperatura(&a, -20.0, 90000);
    VERIFICAR(alerta_estado(&a) == EST_NORMAL);
}

static void estado_alarme_apos_tolerancia(void)
{
    Alerta a = novo();
    alerta_temperatura(&a, -17.0, 1000);
    alerta_temperatura(&a, -17.0, 301000);
    VERIFICAR(alerta_estado(&a) == EST_ATENCAO);   /* exatamente 300 s ainda é tolerado */
    alerta_temperatura(&a, -17.0, 301001);
    VERIFICAR(alerta_estado(&a) == EST_ALARME && alerta_soando(EST_ALARME));
}

static void estado_frio_demais_tambem_alarma(void)
{
    Alerta a = novo();
    alerta_temperatura(&a, -25.0, 0);
    alerta_temperatura(&a, -25.0, 300001);
    VERIFICAR(alerta_estado(&a) == EST_ALARME);
}

static void estado_histerese(void)
{
    Alerta a = novo();
    alerta_temperatura(&a, -17.0, 0);
    alerta_temperatura(&a, -17.0, 300001);
    alerta_temperatura(&a, -18.4, 301000);   /* dentro da faixa, mas sem os 0,5 °C */
    VERIFICAR(alerta_estado(&a) == EST_ALARME);
    alerta_temperatura(&a, -18.5, 302000);
    VERIFICAR(alerta_estado(&a) == EST_NORMAL);
}

static void estado_oscilar_no_limite_alarma(void)
{
    Alerta a = novo();
    for (unsigned long long t = 0; t <= 302000; t += 1000) {
        alerta_temperatura(&a, t / 1000 % 2 == 0 ? -17.9 : -18.1, t);
    }
    VERIFICAR(alerta_estado(&a) == EST_ALARME);
}

static void estado_queda_energia_imediata(void)
{
    Alerta a = novo();
    alerta_temperatura(&a, -21.0, 0);
    a.sem_energia = true;
    VERIFICAR(alerta_estado(&a) == EST_QUEDA_ENERGIA && alerta_soando(EST_QUEDA_ENERGIA));
    a.sem_energia = false;
    VERIFICAR(alerta_estado(&a) == EST_NORMAL);
}

static void estado_sem_sinal_e_prioridade(void)
{
    Alerta a = novo();
    a.sem_sinal = true;
    VERIFICAR(alerta_estado(&a) == EST_SEM_SINAL && alerta_soando(EST_SEM_SINAL));
    a.sem_energia = true;
    VERIFICAR(alerta_estado(&a) == EST_QUEDA_ENERGIA);
}

/* A queda de energia encobre as outras no estado, mas cada causa nova precisa aparecer. */
static void estado_causas_encobertas(void)
{
    Alerta a = novo();
    VERIFICAR(alerta_causas(&a) == 0);
    a.sem_energia = true;
    VERIFICAR(alerta_causas(&a) == CAUSA_ENERGIA);
    alerta_temperatura(&a, -10.0, 0);
    VERIFICAR(alerta_causas(&a) == CAUSA_ENERGIA);   /* ATENCAO ainda não é alarme */
    alerta_temperatura(&a, -10.0, 300001);
    a.sem_sinal = true;
    VERIFICAR(alerta_causas(&a) == (CAUSA_ENERGIA | CAUSA_SINAL | CAUSA_TEMPERATURA));
    VERIFICAR(alerta_estado(&a) == EST_QUEDA_ENERGIA);
}

static void opcoes_padrao_e_invalidas(void)
{
    Opcoes o;
    const char *motivo;
    char *sim[] = { "app", "--sim" };
    char *nada[] = { "app" };
    char *ruim[] = { "app", "--sim", "--tolerancia", "abc" };
    char *faixa[] = { "app", "--sim", "--min", "-18", "--max", "-24" };
    VERIFICAR(opcoes_ler(2, sim, &o, &motivo) && o.min == -24.0 && o.max == -18.0 && o.tolerancia_s == 300);
    VERIFICAR(!opcoes_ler(1, nada, &o, &motivo));
    VERIFICAR(!opcoes_ler(4, ruim, &o, &motivo));
    VERIFICAR(!opcoes_ler(6, faixa, &o, &motivo));
}

void testes_alerta(void)
{
    TESTE(estado_limites_sao_normais);
    TESTE(estado_porta_aberta_nao_alarma);
    TESTE(estado_alarme_apos_tolerancia);
    TESTE(estado_frio_demais_tambem_alarma);
    TESTE(estado_histerese);
    TESTE(estado_oscilar_no_limite_alarma);
    TESTE(estado_queda_energia_imediata);
    TESTE(estado_sem_sinal_e_prioridade);
    TESTE(estado_causas_encobertas);
    TESTE(opcoes_padrao_e_invalidas);
}
