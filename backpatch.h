#pragma once
#include "simbolos.h"
#include <vector>
#include <cstdint>
#include <string>

bool resolverReferencias(std:: vector<uint8_t>& codigoMaquina, TablaSimbolos& tablaSimbolos,
                        ListaReferencias& referencias, std::string& mensajeError);