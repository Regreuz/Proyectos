#pragma once
#include <string>
#include <unordered_map> //contenedor de tabla hash
#include <vector>
#include <cstdint>
#include <cstddef>

struct Simbolo {
    std::string nombre;
    uint32_t direccion = 0;
    bool definida = false;
    bool usada = false;
};

struct ReferenciaPendiente {
    std::string nombreEtiqueta;
    uint32_t posicionDesplazamiento;
    uint32_t direccionSiguienteInstruccion;
    uint8_t tamanioDesplazamiento;
    std::size_t numeroLinea;
    bool resuelta = false;
};

//Para la facilidad de uso
using TablaSimbolos = std::unordered_map<std::string, Simbolo>;
using ListaReferencias = std::vector<ReferenciaPendiente>;

bool registrarEtiqueta(TablaSimbolos& tabla, const std::string& nombre, uint32_t direccion, std::string& error);

void advertirNoUsadas(const TablaSimbolos& tabla);