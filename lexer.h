#pragma once
#include "tipos.h"

Token siguienteToken();

void imprimirToken(const Token& t);
const char* nombreTipoToken(TipoToken t);
int tamR(const std::string& reg_in);