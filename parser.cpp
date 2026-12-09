#include "parser.h"
#include "lexer.h"

#include <iostream>
#include <fstream>
#include <string>
#include <vector> //Estructura de datos dinamica array flexible
#include <regex> //Comprueba si una expresion regular coincide con la cadena destino
#include <cctype> //Para clasificar y transformar caracteres
#include <cstddef> //Manejo de tipos y macros

static std::string Mayusculas(const std::string& s){
    std::string r = s;
    for (char& c : r) c = (char)std::toupper((unsigned char)c);
    return r;
}

//Cantidad de operandos por mnemonicos
int cantidadOperandos(const std::string& mnemonico){
    if (mnemonico == "MOV" || mnemonico == "ADD" || mnemonico == "SUB" || mnemonico == "CMP"){
        return 2;
    }
    if (mnemonico == "JMP"){
        return 1;
    }
    return 0;
}

//Lectura de un operando
bool leerOperando(const std::vector<Token>& tokens, size_t& i, Operando& op, std::string& error){

    if (i >= tokens.size()){
        error = "Faltan operandos, error incesperado";
        return false;
    }

    if (tokens[i].tipo == TOKEN_REGISTRO){
        op.tipo = OP_REGISTRO;
        op.texto = tokens[i].lexema;
        op.tamanio = tokens[i].tamanioBits;
        if (op.tamanio == 0){
            error = "Registro invalido: " + tokens[i].lexema;
            return false;
        }
        i++;
        return true;
    }
    
    if (tokens[i].tipo == TOKEN_NUMERO){
        op.tipo = OP_INMEDIATO;
        op.texto = tokens[i].lexema;
        op.tamanio = 32;    //De momento asi, se ajustara en la codificacion
        i++;
        return true;
    }

    if (tokens[i].tipo == TOKEN_IDENTIFICADOR){
        op.tipo = OP_ETIQUETA;
        op.texto = tokens[i].lexema;
        op.tamanio = 0;
        i++;
        return true;
    }

    if (tokens[i].tipo == TOKEN_CORCHETE_ABRE){
        std::string texto = "[";
        i++;

        if (i >= tokens.size() || tokens[i].tipo == TOKEN_CORCHETE_CIERRA){
            error = "Memoria vacia: []";
            return false;
        }

        while(i < tokens.size() &&tokens[i].tipo != TOKEN_CORCHETE_CIERRA){
            if (tokens[i].tipo == TOKEN_FIN_LINEA || tokens[i].tipo == TOKEN_FIN_ARCHIVO){
                error = "falta ']' en el operando de memoria";
                return false;
            }

            texto += tokens[i].lexema;
            i++;
        }

        if (i >= tokens.size() || tokens[i].tipo != TOKEN_CORCHETE_CIERRA){
            error = "falta ']' en el operando de memoria";
            return false;
        }

        texto += "]";
        i++;

        op.tipo = OP_MEMORIA;
        op.texto = texto;
        op.tamanio = 32;
        return true;
    }

    error = "Operando invalido: " + tokens[i].lexema;
    return false; 
}

//Analisis de la instruccion de inicio a fin de la linea
bool analizarInstruccion(const std::vector<Token>& tokens, Instruccion& instr, std::string& error){
    
    if (tokens.empty()) return false;

    if (tokens[0].tipo == TOKEN_FIN_LINEA) return true; //Para la linea en blanco

    if (tokens[0].tipo != TOKEN_MNEMONICO){
        error = "Se esperaba un mnemonico";
        return false;
    }

    instr.mnemonico = Mayusculas(tokens[0].lexema);
    instr.numeroLinea = tokens[0].numeroLinea;
    instr.tamanioOperacion = 0; //Se calculara en la codificacion

    //Hay algun desconocido en la linea? Prevenimos
    for (size_t k = 1; k < tokens.size(); k++){
        if (tokens[k].tipo == TOKEN_FIN_LINEA || tokens[k].tipo == TOKEN_FIN_ARCHIVO) break;
        //Hace falta con los comentarios? Revisar en la salida
        if (tokens[k].tipo == TOKEN_DESCONOCIDO){
            error = "Simbolo no identificado: " + tokens[k].lexema;
            return false;
        }
    }

    const int c_op = cantidadOperandos(instr.mnemonico);
    size_t i = 1;

    //Para el operando 1
    if (c_op >= 1){
        if(i >= tokens.size() || tokens[i].tipo == TOKEN_FIN_LINEA){
            error = "Faltan operandos";
            return false;
        }

        Operando op1;
        if(!leerOperando(tokens, i, op1, error)) return false;
        instr.operandos.push_back(op1);
    }

    //Para el operando 2
    if (c_op == 2){
        if (i >= tokens.size() || tokens[i].tipo != TOKEN_COMA){
            error = "Falta la coma entre los operandos";
            return false;
        }
        i++;

        if (i >= tokens.size() || tokens[i].tipo == TOKEN_FIN_LINEA){
            error = "Faltan operandos";
            return false;
        }

        Operando op2;
        if (!leerOperando(tokens, i, op2, error)) return false;
        instr.operandos.push_back(op2);
    }

    //Prevenir tokens excedentes
    if (i < tokens.size() && tokens[i].tipo != TOKEN_FIN_LINEA && tokens[i].tipo != TOKEN_FIN_ARCHIVO){
        error = "Se ha sobrepasado la cantidad de Tokens";
        return false;
    }

    //Fijacion del tamanio global de la operacion
    int tamReg = 0;
    for (const auto& op: instr.operandos){
        if (op.tipo == OP_REGISTRO){
            if (tamReg == 0) tamReg = op.tamanio;
            else if (tamReg != op.tamanio){
                error = "Los registros deben ser del mismo tamaño";
                return false;
            }
        }
    }
    instr.tamanioOperacion = tamReg;
    return true;
}

//Parseo, nos dara true si la linea es valida, false si hay errores
bool parsearLinea(const std::vector<Token>& tokens, Instruccion* instrSalida, std::string& error){
    //Previniendo basura
    if(instrSalida){
        *instrSalida = Instruccion{};
        if (!tokens.empty()) instrSalida->numeroLinea = tokens[0].numeroLinea;
    }
    
    //Casos que debemos cubrir 
    if (tokens.empty()) return true;
    if (tokens[0].tipo == TOKEN_FIN_LINEA) return true;
    if (tokens[0].tipo == TOKEN_COMENTARIO) return true;
    if (tokens[0].tipo == TOKEN_DIRECTIVA) return true;
    
    size_t i = 0;
    Instruccion instr;
    instr.numeroLinea = tokens[0].numeroLinea; //Numero de linea del primer token
    instr.tamanioOperacion = 0;

    while (i+1 < tokens.size() && tokens[i].tipo == TOKEN_IDENTIFICADOR && tokens[i+1].tipo == TOKEN_DOS_PUNTOS){
        instr.etiquetas.push_back(tokens[i].lexema);
        i += 2;
    }

    //Solo etiquetas
    if (i >= tokens.size() || tokens[i].tipo == TOKEN_FIN_LINEA){
        if(!instr.etiquetas.empty()){
            instr.esSoloEtiqueta = true;
            if(instrSalida) *instrSalida = instr;
            return true;
        }
        return true;
    }

    // Etiquetas + Instrucciones
    if (tokens[i].tipo == TOKEN_MNEMONICO){
        std::vector<Token> resto(tokens.begin() + i, tokens.end());
        if (!analizarInstruccion(resto, instr, error)) return false;
        if (instrSalida) *instrSalida = instr;
        return true;
    }

    error = "Error, la linea no puede reconocerse";
    return false;
}

//Parser que exige tokens al lexer
bool parsearArchivo(std::vector<Instruccion>& instrucciones){

    bool ok = true;
    std::vector<Token> lineaActual;

    while (true){
        Token t = siguienteToken();

        if (t.tipo == TOKEN_FIN_ARCHIVO){
            //Primero procesar si la utima linea quedo pendiente
            if (!lineaActual.empty()){
                std::string error;
                Instruccion instr{};
                if(!parsearLinea(lineaActual, &instr, error)){
                    std::cerr << "[parse] linea" << t.numeroLinea << ":" << error << std::endl;
                    ok = false;
                } else if(!instr.mnemonico.empty() || !instr.etiquetas.empty()){
                    instrucciones.push_back(instr);
                }
                lineaActual.clear();
            }
            break;
        }

        lineaActual.push_back(t);

        if (t.tipo == TOKEN_FIN_LINEA){
            std::string error;
            Instruccion instr{};
            if(!parsearLinea(lineaActual, &instr, error)){
                std::cerr << "[parse] linea " << t.numeroLinea << ": " << error << std::endl;
                ok = false;
            } else if(!instr.mnemonico.empty() || !instr.etiquetas.empty()){
                instrucciones.push_back(instr);
            }
            lineaActual.clear();
        }
    }

    return ok;
}
