#pragma once
#include "tipos.h"
#include "simbolos.h"

#include <vector>
#include <string>
#include <cstdint>

typedef struct {
    std::vector<uint8_t> bytes;
    size_t numeroLinea;
    std::string mnemonico;
} InstruccionCodificada;

//Contexto del ensamblador que viaje entre fases
struct ContextoEnsamblado {
    TablaSimbolos tabla;
    ListaReferencias referencias;
    uint32_t contadorLocalidad = 0;
};

bool codificarInstruccion(const Instruccion& instr, InstruccionCodificada& out, 
                        ContextoEnsamblado& ctx, std::string& error);
                        
bool codificarPrograma(const std::vector<Instruccion>& instrucciones,ContextoEnsamblado& ctx, 
                      std::vector<InstruccionCodificada>& salida,
                      std::vector<std::string>& errores);

void imprimirInstruccionCodificada(const InstruccionCodificada& ic);