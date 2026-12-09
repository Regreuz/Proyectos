#include "lectura.h"
#include "parser.h"
#include "codificacion.h"
#include "simbolos.h"
#include "backpatch.h"

#include <iostream>
#include <fstream>
#include <string>
#include <vector>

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

    for (const auto& instr : instrucciones){
        //Registro de etiquetas declaradas en la entrada
        for (const auto& etq : instr.etiquetas){
            std::string err;
            if (!registrarEtiqueta(ctx.tabla, etq,ctx.contadorLocalidad, err)){
                errores.push_back("linea " + std::to_string(instr.numeroLinea) + ": " + err);
                okCod = false;
            }
        }

        if (instr.esSoloEtiqueta) continue;

        InstruccionCodificada ic;
        std::string error;

        if(codificarIntruccion(instr, ic, ctx, error)){
            ctx.contadorLocalidad += (uint32_t)ic.bytes.size();
            codificadas.push_back(ic);
        }else{
            errores.push_back("linea " + std::to_string(instr.numeroLinea) + ": " + error);
            okCod = false;
        }
    }

    //Concatenacion de buffer en memoria
    std::vector<uint8_t> codigoMaquina;
    for (const auto& ic: codificadas)
        codigoMaquina.insert(codigoMaquina.end(), ic.bytes.begin(), ic.bytes.end());

    std::string errBack;
    bool okBack = resolverReferencias(codigoMaquina, ctx.tabla, ctx.referencias, errBack);

    if (!okBack){
        errores.push_back(errBack);
    }

    advertirNoUsadas(ctx.tabla);

    //Mostrar resultados
    std::cout <<"Codigo Maquina";
    for (size_t k = 0; k < codigoMaquina.size(); ++k){
        std::printf("%02X", codigoMaquina[k]);
        if ((k+1)%16==0) std::printf("\n");
    }
    std::printf("\n");

    if (!okParse || !okCod || !okBack){
        for (const std::string& e : errores) std::cerr << "[error] " << e << "\n";
        std::cerr << "Compilacion con errores\n";
    } else {
        std::cout << "Programa codificado correctamente, salida:\n";
    }
    cerrarLectura();

    return (okParse && okCod && okBack) ? 0 : -1;
}