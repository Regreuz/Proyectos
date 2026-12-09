#include "lectura.h"
#include "parser.h"
#include "codificacion.h"
#include "simbolos.h"
#include "backpatch.h"

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdio>

int main(int argc, char *argv[]){

    // Fallo en la apertura y busqueda de archivo
    if (argc < 2){
        std:: cerr << "Error: No se encontro el archivo" << std::endl;
        return -1;    
    }

    std::ifstream archivo;
    archivo.open(argv[1], std::ios::in);

    //Fallo en no se pudo abrir el archivo
    if (!archivo.is_open()){
        std:: cerr <<"Error: No se puede abrir el archivo" << argv[1] << std::endl;
        return -1;
    }

    std::cout << "Archivo " << argv[1] << " abierto correctamente" << std::endl;

    inicializarLectura(std::move(archivo));

    //Parseo los datos que quiere el parse los saca del lexer
    std::vector<Instruccion> instrucciones;
    bool okParse = parsearArchivo(instrucciones);

    //Codificacion del buffer + registro de etiquetas y pendientes
    ContextoEnsamblado ctx;
    std::vector<InstruccionCodificada> codificadas;
    std::vector<std::string> errores;
    
    bool okCod = true; 
    bool ErrorCodificacion = false;
    for (const auto& instr : instrucciones){
        if(ErrorCodificacion) break;

        //Registro de etiquetas declaradas en la entrada
        for (const auto& etq : instr.etiquetas){
            std::string err;
            if (!registrarEtiqueta(ctx.tabla, etq,ctx.contadorLocalidad, err)){
                errores.push_back("linea " + std::to_string(instr.numeroLinea) + ": " + err);
                okCod = false;
                ErrorCodificacion = true;
                break;
            }
        }

        if (ErrorCodificacion) break;
        if (instr.esSoloEtiqueta) continue;

        InstruccionCodificada ic;
        std::string error;

        if(codificarInstruccion(instr, ic, ctx, error)){
            //Impresiones para debugear
            /*
            std::cerr << "[debug] linea " << instr.numeroLinea 
                << " (" << instr.mnemonico << "): ";
            for (uint8_t b : ic.bytes) std::cerr << std::hex << (int)b << " ";
            std::cerr << std::dec << " [tam=" << ic.bytes.size() 
                << ", contador antes=" << ctx.contadorLocalidad << "]" << std::endl;
            */
            ctx.contadorLocalidad += (uint32_t)ic.bytes.size();
            codificadas.push_back(ic);
        }else{
            errores.push_back("linea " + std::to_string(instr.numeroLinea) + ": " + error);
            okCod = false;
            ErrorCodificacion = true; //Prevenimos que los saltos sean incorretos
        }
    }

    //Concatenacion de buffer en memoria
    std::vector<uint8_t> codigoMaquina;
    for (const auto& ic: codificadas)
        codigoMaquina.insert(codigoMaquina.end(), ic.bytes.begin(), ic.bytes.end());

    std::string errBack;
    bool okBack = true;
    
    if (okCod && okParse){
        okBack = resolverReferencias(codigoMaquina, ctx.tabla, ctx.referencias, errBack);
        if (!okBack){
            errores.push_back(errBack);
        }
    }else {
        okBack = false; //No intentar backpatch sobre un buffer invalido
    }

    advertirNoUsadas(ctx.tabla);

    //Mostrar resultados
    size_t posBuffer = 0;
    for (auto& ic : codificadas){
        for(size_t i = 0; i < ic.bytes.size(); i++){
            ic.bytes[i] = codigoMaquina[posBuffer + i];
        }
        posBuffer += ic.bytes.size();
    }
    std::printf("Codigo Maquina: \n");

    size_t offsetActual = 0;
    for (const auto& ic : codificadas){
        std::printf("%04zX ", offsetActual);

        //bytes
        for (uint8_t b: ic.bytes){
            std::printf("%02X ", b);
        }
        //mnemonico
        std::printf(" ; %s\n", ic.mnemonico.c_str());
        offsetActual += ic.bytes.size();
    }

    std::printf("\nTotal: %zu bytes\n", codigoMaquina.size());

    if (!okParse || !okCod || !okBack){
        for (const std::string& e : errores) std::cerr << "[error] " << e << "\n";
        std::cerr << "Compilacion con errores\n";
    } else {
        std::cout << "Codificado correctamente\n";
    }
    cerrarLectura();

    return (okParse && okCod && okBack) ? 0 : -1;
}