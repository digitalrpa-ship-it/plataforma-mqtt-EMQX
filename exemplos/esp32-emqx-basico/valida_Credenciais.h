#pragma once
// =====================================================================================
//  valida_Credenciais.h  -  Carrega credenciais.h e BARRA a compilacao se faltar algo.
// =====================================================================================

#if __has_include("credenciais.h")
#include "credenciais.h"
#else
#error "Falta credenciais.h: copie credenciais_exemplo.h para credenciais.h (mesma pasta) e preencha."
#endif

#if !defined(WIFI_SSID) || !defined(WIFI_SENHA) || !defined(MQTT_USUARIO) || !defined(MQTT_SENHA)
#error "credenciais.h incompleto: defina WIFI_SSID, WIFI_SENHA, MQTT_USUARIO e MQTT_SENHA (veja credenciais_exemplo.h)."
#endif

// Comparacao de textos em tempo de compilacao.
constexpr bool credencialTextosIguais(const char *a, const char *b) {
  return (*a == *b) && (*a == '\0' || credencialTextosIguais(a + 1, b + 1));
}

// Impede gravar um firmware com campos ainda nao preenchidos.
static_assert(!credencialTextosIguais(WIFI_SSID, "PREENCHA_AQUI"),    "Preencha WIFI_SSID em credenciais.h");
static_assert(!credencialTextosIguais(WIFI_SENHA, "PREENCHA_AQUI"),   "Preencha WIFI_SENHA em credenciais.h");
static_assert(!credencialTextosIguais(MQTT_USUARIO, "PREENCHA_AQUI"), "Preencha MQTT_USUARIO em credenciais.h");
static_assert(!credencialTextosIguais(MQTT_SENHA, "PREENCHA_AQUI"),   "Preencha MQTT_SENHA em credenciais.h");
