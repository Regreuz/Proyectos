//Tabla de referencias pendientes, cruzadas y las resuelves.
//Desplazamiento

#include "backpatch.h"
#include <iostream>
#include <limits> // Da info acerca de propiedades o tipos aritmeticos

static bool escribirLE(std::vector<uint8_t>& bytes, uint32_t pos, int32_t valor, uint8_t tamano){
    //Validar que la escritura cabe en el buffer
    if (pos > bytes.size() || tamano > bytes.size() - pos){
        return false;
    }
    
    uint32_t v = (uint32_t)valor; //Complemento a dos
    for (uint8_t k = 0; k < tamano; ++k){
        bytes[pos + k] = (uint8_t)((v >> (8*k)) & 0xFF);
    }
    return true;
}

bool resolverReferencias(std::vector<uint8_t>& codigoMaquina, TablaSimbolos& tablaSimbolos, 
                        ListaReferencias& referencias, std::string& mensajeError){
    
    bool ok = true;

    for (auto& ref : referencias){
        if (ref.resuelta) continue;

        //Busqueda de etiqueta
        auto it = tablaSimbolos.find(ref.nombreEtiqueta);
        if (it == tablaSimbolos.end() || !it->second.definida){
            mensajeError = "linea " + std::to_string(ref.numeroLinea) + ": simbolo no definido'" + ref.nombreEtiqueta + "'";
            ok = false;
            continue;
        }
        Simbolo& sim = it->second;

        //Desplazamiento relativo con signo
        int64_t disp = (int64_t)sim.direccion - (int64_t)ref.direccionSiguienteInstruccion;

        //Verificar si esta dentro del rango
        if (ref.tamanioDesplazamiento == 1){
            if (disp < -128 || disp > 127){
                mensajeError = "linea " + std::to_string(ref.numeroLinea) + ": desplazamiento fuera de rango (" + std::to_string(disp) + ")";
                
                ok = false;
                continue;
            }
        }else if(ref.tamanioDesplazamiento == 4){
            if (disp < INT32_MIN || disp > INT32_MAX){
                mensajeError = "linea " + std::to_string(ref.numeroLinea) + ": desplazamiento fuera de rango";
                ok = false;
                continue;
            }
        }else{
            mensajeError = "Longitud de desplazamiento invalida";
            ok = false;
            continue;
        }

        //Escritura en little-endian en el buffer
        if (!escribirLE(codigoMaquina, ref.posicionDesplazamiento, (int32_t)disp, ref.tamanioDesplazamiento)){
            mensajeError = "linea" + std::to_string(ref.numeroLinea) + ": posicion fuera de rango";
            ok = false;
            continue; //No marcar como resulta
        }

        //Marcar resuelta y etiqueta usada
        ref.resuelta = true;
        sim.usada = true;
    }
    return ok;
}