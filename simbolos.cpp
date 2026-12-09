#include "simbolos.h"

#include <iostream>

//Registro de la etiqueta (false si esta definida que son los duplicados)
bool registrarEtiqueta(TablaSimbolos& tabla, const std::string& nombre, uint32_t direccion, std::string& error){
    auto it = tabla.find(nombre);
    if (it != tabla.end() && it ->second.definida){
        error = "Etiqueta duplicada: " + nombre;
        return false;
    }

    Simbolo& s = tabla[nombre];
    s.nombre = nombre;
    s.direccion = direccion;
    s.definida = true;

    return true;
}

//Buscar simbolo
const Simbolo* buscarSimbolo(const TablaSimbolos& tabla, const std::string& nombre){
    auto it = tabla.find(nombre);
    return it == tabla.end() ? nullptr : &it->second; //Si no los encuentra manda el nullptr
}

void advertenciaNoUsada(const TablaSimbolos& tabla){
    for (const auto& kv : tabla){
        if (kv.second.definida && !kv.second.usada)
            std::cerr << "[advertencia] etiqueta '" << kv.first << "' declarada, pero nunca usada\n";
    }
}