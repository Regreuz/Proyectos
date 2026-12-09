#include "lectura.h"
#include "lexer.h"

#include <iostream>
#include <fstream>
#include <string>
#include <vector> //Estructura de datos dinamica array flexible
#include <regex> //Comprueba si una expresion regular coincide con la cadena destino
#include <cctype> //Para clasificar y transformar caracteres
#include <cstddef> //Manejo de tipos y macros

//Transformar todo a mayusculas para evitar que funciones solo para un caso

static std::string Mayusculas(const std::string& s){
    std::string r = s;
    for (char& c : r) c = (char)std::toupper((unsigned char)c);
    return r;
}

//Tamanio de los registros, cuantos bits
int tamR(const std::string& reg_in){
    const std::string reg = Mayusculas(reg_in);

    if (reg == "AL" || reg == "AH" || reg == "BL" || reg == "BH" ||
        reg == "CL" || reg == "CH" || reg == "DL" || reg == "DH"){
            return 8;
        }

    if (reg == "AX" || reg == "BX" || reg == "CX" || reg == "DX" ||
        reg == "SI" || reg == "DI" || reg == "SP" || reg == "BP"){
            return 16;
        }
    
    if (reg == "EAX" || reg == "EBX" || reg == "ECX" || reg == "EDX" ||
        reg == "ESI" || reg == "EDI" || reg == "ESP" || reg == "EBP"){
            return 32;
        }

    return 0; //No es registro valido
}

//Tablas con palabras reservadas
static const std::vector<std::string> MNEMONICOS = {
    "MOV", "ADD", "SUB", "CMP", "JMP"
};

static const std::vector<std::string> REGISTROS = { 
    //32 bits
    "EAX", "EBX", "ECX", "EDX", "ESI", "EDI", "ESP", "EBP", 
    //16 bits
    "AX", "BX", "CX", "DX", "SI", "DI", "SP", "BP",
    //8 bits
    "AH", "BH", "CH", "DH", "AL", "BL", "CL", "DL"
};

static const std::vector<std::string> DIRECTIVAS = {
    "BITS", "SECTION", "GLOBAL", "DB", "DW", "DD"
};

//Reconocer con regex los patrones de los tokens

//Numero decimal
static const std::regex RE_DECIMAL(R"(^[0-9]+$)");

// Número hexadecimal: 0x1F  o  1Ah  o  0FFh
static const std::regex RE_HEX_0X(R"(^0[xX][0-9a-fA-F]+$)");
static const std::regex RE_HEX_H (R"(^[0-9][0-9a-fA-F]*[hH]$)");

// Identificador / etiqueta
static const std::regex RE_IDENTIFICADOR(R"(^[A-Za-z_][A-Za-z0-9_]*$)");

//Operadores aritmeticos
static bool esOperador(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '%';
}

//Clasificacion de la palabra
static TipoToken clasificacionPalabra(const std::string& lexIn){
    const std::string lex = Mayusculas(lexIn);

    for(const auto& m: MNEMONICOS){
        if (lex == m) return TOKEN_MNEMONICO;
    }
    for(const auto& r: REGISTROS){
        if (lex == r) return TOKEN_REGISTRO;
    }
    for(const auto& d: DIRECTIVAS){
        if (lex == d) return TOKEN_DIRECTIVA;
    }

    if (std::regex_match(lexIn, RE_DECIMAL)) return TOKEN_NUMERO;
    if (std::regex_match(lexIn, RE_HEX_0X) || std::regex_match(lexIn, RE_HEX_H)) return TOKEN_NUMERO;
    if (std::regex_match(lexIn, RE_IDENTIFICADOR)) return TOKEN_IDENTIFICADOR;

    return TOKEN_DESCONOCIDO;
}

// Tokenizacion de la linea completita

static void tokenizarLinea(const std::string& linea, size_t numeroLinea, std::vector<Token>& salida){

    const size_t n = linea.size();
    size_t i = 0;

    while (i < n){
        const char c = linea[i];
        
        //Espacios en blanco ignorarlos
        if (c==' ' || c=='\t'){
            i++;
            continue;
        }

        //Comentarios
        if (c == ';'){
            Token t;
            t.tipo = TOKEN_COMENTARIO;
            t.lexema = linea.substr(i);
            t.numeroLinea = numeroLinea;
            t.columna = i + 1;
            t.tamanioBits = 0;
            salida.push_back(t);
            i = n;
            break;
        }

        //Delimitadores
        if (c == ','){
            salida.push_back({TOKEN_COMA, "," , numeroLinea, i + 1, 0});
            i++;
            continue;
        }

        if (c == '['){
            salida.push_back({TOKEN_CORCHETE_ABRE, "[", numeroLinea, i + 1, 0});
            i++;
            continue;
        }

        if (c == ']'){
            salida.push_back({TOKEN_CORCHETE_CIERRA, "]", numeroLinea, i + 1, 0});
            i++;
            continue;
        }

        if (c == ':'){
            salida.push_back({TOKEN_DOS_PUNTOS, ":", numeroLinea, i + 1, 0});
            i++;
            continue;
        }

        //Operadores
        if (esOperador(c)){
            salida.push_back({TOKEN_OPERADOR, std::string(1, c), numeroLinea, i + 1, 0});
            i++;
            continue;
        }

        //Palabras, letras, digitos, '_'
        if (std::isalnum((unsigned char)c) || c == '_'){
            size_t inicio = i;
            while (i < n && (std::isalnum((unsigned char)linea[i]) || linea[i] == '_')) i++;
        
            std::string lex = linea.substr(inicio, i - inicio);

            Token t;
            t.tipo = clasificacionPalabra(lex);
            t.lexema = lex;
            t.numeroLinea = numeroLinea;
            t.columna = inicio + 1;

            if (t.tipo == TOKEN_REGISTRO){
                t.tamanioBits = tamR(lex);
            } else {
                t.tamanioBits = 0;
            }

            salida.push_back(t);

            continue;
        }
        
        salida.push_back({TOKEN_DESCONOCIDO, std::string(1, c), numeroLinea, i + 1, 0});
        i++;
    }

    //Fin de linea
    Token eol;
    eol.tipo = TOKEN_FIN_LINEA;
    eol.lexema = "\n";
    eol.numeroLinea = numeroLinea;
    eol.columna = n + 1;
    eol.tamanioBits = 0;
    salida.push_back(eol);
}

// Buffer de los tokens

static std::vector<Token> bufferTokens;
static size_t indiceBuffer = 0;
static bool finDetectado = false;

static void emitirFinDeArchivo(size_t linea, size_t col){
    bufferTokens.clear();
    indiceBuffer = 0;
    Token t;
    t.tipo = TOKEN_FIN_ARCHIVO;
    t.lexema = "";
    t.numeroLinea = linea;
    t.columna = col;
    t.tamanioBits = 0;
    bufferTokens.push_back(t);
    finDetectado = true;
}

Token siguienteToken(){

    //Hay Tokens disponibles en el buffer
    if (indiceBuffer < bufferTokens.size()){
        return bufferTokens[indiceBuffer++];
    }

    //Si se ha detectado el final del archivo
    if (finDetectado){
        Token t;
        t.tipo = TOKEN_FIN_ARCHIVO;
        t.lexema = "";
        //Si no hay tokens en el buffer, usar la ultima linea y columna
        t.numeroLinea = bufferTokens.empty() ? 0: bufferTokens.back().numeroLinea;
        t.columna = bufferTokens.empty() ? 0: bufferTokens.back().columna;
        t.tamanioBits = 0;
        return t;
    }

    //Pedir linea nueva de lectura
    std::string linea = siguienteLinea();
    if (esFinDeArchivo(linea)){
        emitirFinDeArchivo((size_t)lineasLeidas(), 1);
        return bufferTokens[indiceBuffer++];
    }

    //Limpiar el buffer y tokenizar la nueva linea
    bufferTokens.clear();
    indiceBuffer = 0;
    tokenizarLinea(linea, (size_t)lineasLeidas(), bufferTokens);
    return bufferTokens[indiceBuffer++];   
}

//Para imprimir y verificar si hay algo inesperado

const char* nombreTipoToken(TipoToken t){
    switch(t){
        case TOKEN_MNEMONICO: return "MNEMONICO";
        case TOKEN_REGISTRO: return "REGISTRO";
        case TOKEN_IDENTIFICADOR: return "IDENTIFICADOR";
        case TOKEN_NUMERO: return "NUMERO";
        case TOKEN_COMA: return "COMA";
        case TOKEN_CORCHETE_ABRE: return "CORCHETE_ABRE";
        case TOKEN_CORCHETE_CIERRA: return "CORCHETE_CIERRA";
        case TOKEN_OPERADOR: return "OPERADOR";
        case TOKEN_DIRECTIVA: return "DIRECTIVA";
        case TOKEN_COMENTARIO: return "COMENTARIO";
        case TOKEN_DESCONOCIDO: return "DESCONOCIDO";
        case TOKEN_FIN_LINEA: return "FIN_LINEA";
        case TOKEN_FIN_ARCHIVO: return "FIN_ARCHIVO";
        default: return "TIPO_NO_RECONOCIDO";
    }
}

void imprimirToken(const Token& t){
    std::cout << "[" << nombreTipoToken(t.tipo) <<"] '" << t.lexema <<"' (L"
    << t.numeroLinea << ", C " << t.columna << ", bits= " << t.tamanioBits << ")\n";
}