#pragma once
#include <string>
#include <vector>
#include <cstddef>

//Tipos de tokens
typedef enum {
    TOKEN_MNEMONICO,
    TOKEN_REGISTRO,
    TOKEN_IDENTIFICADOR,
    TOKEN_NUMERO,
    TOKEN_COMA,
    TOKEN_CORCHETE_ABRE,
    TOKEN_CORCHETE_CIERRA,
    TOKEN_DOS_PUNTOS,
    TOKEN_OPERADOR,
    TOKEN_DIRECTIVA,
    TOKEN_COMENTARIO, 
    TOKEN_FIN_LINEA,
    TOKEN_FIN_ARCHIVO,
    TOKEN_DESCONOCIDO,
} TipoToken;

//Estructura del token
typedef struct {
    TipoToken tipo;
    std::string lexema;
    size_t numeroLinea;
    size_t columna;
    int tamanioBits; // Solo para registros, 0 si no es registro
} Token;

//Estructuras del parser
typedef enum {
    OP_REGISTRO,
    OP_INMEDIATO,
    OP_ETIQUETA,
    OP_MEMORIA
} TipoOperando;

typedef struct{
    TipoOperando tipo;
    std::string texto;
    int tamanio;
} Operando;

typedef struct{
    std::string mnemonico;
    std::vector<Operando> operandos;
    size_t numeroLinea;
    int tamanioOperacion; //Tamanio global de la instruccion
    std::vector<std::string> etiquetas; //Etiquetas en esta linea
    bool esSoloEtiqueta = false; //linea sin instruccion
} Instruccion;