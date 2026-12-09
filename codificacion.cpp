#include "codificacion.h"
#include "simbolos.h"

#include <iostream>
#include <string>
#include <vector>
#include <cstdint>
#include <cctype>
#include <limits>

//Tablas de indices

//Para 8 bits
static int indiceRegistros8(const std::string& r){
    if (r == "AL") return 0;
    if (r == "CL") return 1;
    if (r == "DL") return 2;
    if (r == "BL") return 3;
    if (r == "AH") return 4;
    if (r == "CH") return 5;
    if (r == "DH") return 6;
    if (r == "BH") return 7;
    return -1;   // no es registro de 8 bits
}

//Para 16 bits
static int indiceRegistros16(const std::string& r){
    if (r == "AX") return 0;
    if (r == "CX") return 1;
    if (r == "DX") return 2;
    if (r == "BX") return 3;
    if (r == "SP") return 4;
    if (r == "BP") return 5;
    if (r == "SI") return 6;
    if (r == "DI") return 7;
    return -1;   // no es registro de 16 bits
}

//Para 32 bits
static int indiceRegistro32(const std::string& r) {
    if (r == "EAX") return 0;
    if (r == "ECX") return 1;
    if (r == "EDX") return 2;
    if (r == "EBX") return 3;
    if (r == "ESP") return 4;
    if (r == "EBP") return 5;
    if (r == "ESI") return 6;
    if (r == "EDI") return 7;
    return -1;   // no es registro de 32 bits
}

static int bitsDeRegistro(const std::string& r){
    if (indiceRegistros8(r) >= 0) return 8;
    if (indiceRegistros16(r) >= 0) return 16;
    if (indiceRegistro32(r) >= 0) return 32;
    return -1;   // no es un registro soportado
}

//Determinar a que indice deberia ir
static int indiceSegunTam (const std::string& r, int bits){
    if (bits == 8) return indiceRegistros8(r);
    if (bits == 16) return indiceRegistros16(r);
    if (bits == 32) return indiceRegistro32(r);
    return -1;   // no es un tamaño de registro soportado
}

//ModR/M, mod=11, (reg/reg)
static uint8_t modRM_RegReg(int reg, int rm) {
    return (uint8_t)(0xC0 | ((reg & 0x7) << 3) | (rm & 0x7));
}

//ModR/M, mod=11, extension de opcode
static uint8_t modRM_ExtOp(int ext, int rm){
    return (uint8_t)(0xc0 | ((ext & 7) << 3) | (rm & 7));
}

//Parser del numero
static bool parsearNumero(const std::string& s, uint32_t& out){
    if (s.empty()) return false;
    std::string t = s;

    if (t.back()=='h' || t.back()=='H'){
        t.pop_back();
        try {
            out = (uint32_t)std::stoul(t, nullptr, 16);
            return true;
        } catch (...) {
            return false;
        }
    }

if (t.size() > 2 && t[0]=='0' && (t[1]=='x'||t[1]=='X')){
        t = t.substr(2);
        try {
            out = (uint32_t)std::stoul(t, nullptr, 16);
            return true;
        } catch (...) {
            return false;
        }
    }

    try {
        out = (uint32_t)std::stoul(t, nullptr, 10);
        return true;
    } catch (...) {
        return false;
    }
}

//Auxiliar para prefijo
static void prefijoDeTamanio(std::vector<uint8_t>& b, int bits){
    if (bits == 16) b.push_back(0x66);
    //32 bits no necesita prefijo
}

//MOV reg, reg
//Opcodes: 88 /r (r/m8, r8), 89 /r (r/m32, r32), 8A /r, 8B /r
static bool codificarMOV_RegReg(const Instruccion& instr, InstruccionCodificada& out, std::string& error) {
    
    const auto& op1 = instr.operandos[0];
    const auto& op2 = instr.operandos[1];
    int bits = op1.tamanio;

    if (bits != op2.tamanio){
        error = "MOV reg,reg: los registros deben ser del mismo tamaño";
        return false;
    }
    
    int dst = indiceSegunTam(op1.texto, bits);
    int src = indiceSegunTam(op2.texto, bits);

    if (dst < 0 || src < 0) {
        error = "MOV reg,reg: registro no soportado";
        return false;
    }

    if (bits == 8) out.bytes.push_back(0x88);                              
    else if (bits == 16) {
        out.bytes.push_back(0x66); 
        out.bytes.push_back(0x89); 
    }

    else out.bytes.push_back(0x89);                             

    out.bytes.push_back(modRM_RegReg(src, dst));                           
    return true;
}

// Para la ALU (ADD, SUB, CMP con registros reg, reg)
static bool codificarALU_RegReg(const Instruccion& instr, InstruccionCodificada& out, std::string& error,
                            uint8_t opcode8, uint8_t opcode32, const std::string& nombre) {
    
    const auto& op1 = instr.operandos[0];
    const auto& op2 = instr.operandos[1];
    int bits = op1.tamanio;

    if (bits != op2.tamanio){
        error = "Operación ALU reg,reg: los registros deben ser del mismo tamaño";
        return false;
    }
    
    int dst = indiceSegunTam(op1.texto, bits);
    int src = indiceSegunTam(op2.texto, bits);

    if (dst < 0 || src < 0) {
        error = "Operación ALU reg,reg: registro no soportado";
        return false;
    }

    if (bits == 8) out.bytes.push_back(opcode8);                              
    else if (bits == 16) {
        out.bytes.push_back(0x66); 
        out.bytes.push_back(opcode32); 
    }

    else out.bytes.push_back(opcode32);                             

    out.bytes.push_back(modRM_RegReg(src, dst));                           
    return true;
}

// MOV reg, inmediato 
// Opcode: B8+rd id  MOV reg, imm
static bool codificarMOV_RegInm(const Instruccion& instr, InstruccionCodificada& out, std::string& error) {
    
    const auto& op1 = instr.operandos[0];
    uint32_t imm = 0;

    if (!parsearNumero(instr.operandos[1].texto, imm)){
        error = "MOV reg,imm: inmediato no numérico: " + instr.operandos[1].texto;
        return false;
    }

    int bits = op1.tamanio;
    int idx = indiceSegunTam(op1.texto, bits);
    if (idx < 0) {
        error = "MOV reg,imm: registro no soportado";
        return false;
    }

    if (bits == 8) {
        out.bytes.push_back((uint8_t)(0xB0 + idx));   // B0+rd
        out.bytes.push_back((uint8_t)(imm & 0xFF));   // imm8
    } else if (bits == 16) {
        out.bytes.push_back(0x66);
        out.bytes.push_back((uint8_t)(0xB8 + idx));
        out.bytes.push_back((uint8_t)(imm & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 8) & 0xFF));
    } else {
        out.bytes.push_back((uint8_t)(0xB8 + idx));
        out.bytes.push_back((uint8_t)(imm & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 8) & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 16) & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 24) & 0xFF));
    }
    return true;
}

// Codificacion de la ALU (ADD, SUB, CMP, con reg,imm), (80, 81 con extension) 
static bool codificarALU_RegInm (const Instruccion& instr, InstruccionCodificada& out, std::string& error,
                                int ext, const char* nombre) {
    
    const auto& op1 = instr.operandos[0];
    uint32_t imm = 0;

    if (!parsearNumero(instr.operandos[1].texto, imm)){
        error = std::string(nombre) + ": inmediato no numerico";
        return false;
    }

    int bits = op1.tamanio;
    int idx = indiceSegunTam(op1.texto, bits);
    if (idx < 0) {
        error = std::string(nombre) + " reg,imm: registro no soportado";
        return false;
    }

    if (bits == 8) {
        out.bytes.push_back(0x80);   
        out.bytes.push_back(modRM_ExtOp(ext, idx));
        out.bytes.push_back((uint8_t)(imm & 0xFF));   
    } else if (bits == 16) {
        out.bytes.push_back(0x66);
        out.bytes.push_back(0x81);   
        out.bytes.push_back(modRM_ExtOp(ext, idx));
        out.bytes.push_back((uint8_t)(imm & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 8) & 0xFF));
    } else {
        out.bytes.push_back(0x81);   
        out.bytes.push_back(modRM_ExtOp(ext, idx));
        out.bytes.push_back((uint8_t)(imm & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 8) & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 16) & 0xFF));
        out.bytes.push_back((uint8_t)((imm >> 24) & 0xFF));
    }
    return true;
}

static bool codificarJMP_Etiqueta(const Instruccion& instr, InstruccionCodificada& out, ContextoEnsamblado& ctx, std::string& error){
    if (instr.operandos[0].tipo != OP_ETIQUETA){
        error = "JMP: solo se sorportan saltos a etiqueta (rel32)";
        return false;
    }

    const std::string& etq = instr.operandos[0].texto;

    //Direccion de donde empieza JMP y donde termina
    uint32_t dirInicio = ctx.contadorLocalidad;
    uint32_t tamSalto = 5;
    uint32_t dirSig = dirInicio + tamSalto;

    //Opcpde+disp32
    out.bytes.push_back(0xE9);
    out.bytes.push_back(0x00);
    out.bytes.push_back(0x00);
    out.bytes.push_back(0x00);
    out.bytes.push_back(0x00);

    //Salto hacia atras
    auto it = ctx.tabla.find(etq);
    if (it != ctx.tabla.end()&&it->second.definida){
        int64_t disp = (int64_t)it->second.direccion - (int64_t)dirSig;

        if (disp < INT32_MIN || disp > INT32_MAX){
            error = "JMP " + etq + "fuera de rango";
            return false;
        }

        //En este caso el opcode ya esta en out.bytes[0]
        uint32_t v = (uint32_t)(int32_t)disp;
        out.bytes[1] = (uint8_t)(v & 0xFF);
        out.bytes[2] = (uint8_t)((v>>8)& 0xFF);
        out.bytes[3] = (uint8_t)((v>>16)& 0xFF);
        out.bytes[4] = (uint8_t)((v>>24)& 0xFF);
        it->second.usada = true;
        return true;
    }

    //Caso en el que el salto va hacia adelante
    //Se registra la referencia pendiente, la posicion del disp dentro del buffer global
    //contadorLocalidad (inicio) + 1
    ReferenciaPendiente ref;
    ref.nombreEtiqueta = etq;
    ref.posicionDesplazamiento = dirInicio + 1;
    ref.direccionSiguienteInstruccion = dirSig;
    ref.tamanioDesplazamiento = 4;
    ref.numeroLinea = instr.numeroLinea;
    ref.resuelta = false;
    ctx.referencias.push_back(ref);

    //Si la etiqueta existe, pero aun no aparece se marca como usada
    if (it != ctx.tabla.end()) it->second.usada = true;

    return true;
}

//Codificacion de la instruccion
bool codificarInstruccion(const Instruccion& instr, InstruccionCodificada& out, ContextoEnsamblado& ctx, std::string& error){
    out.bytes.clear();
    out.numeroLinea = instr.numeroLinea;
    out.mnemonico   = instr.mnemonico;

    if (instr.operandos.empty()) {
        error = "Instrucción sin operandos";
        return false;
    }

    if(instr.mnemonico == "JMP"){
        if(instr.operandos[0].tipo == OP_ETIQUETA)
            return codificarJMP_Etiqueta(instr, out, ctx, error);
        error = "JMP: combinacion no soportada";
        return false;
    }

    //Las demas operaciones que necesitan de dos operandos
    if (instr.operandos.size() != 2) {
        error = "Se esperaban 2 operandos para " + instr.mnemonico;
        return false;
    }

    const Operando& op1 = instr.operandos[0];
    const Operando& op2 = instr.operandos[1];

    //MOV
    if (instr.mnemonico == "MOV") {
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_REGISTRO)
            return codificarMOV_RegReg(instr, out, error);
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_INMEDIATO)
            return codificarMOV_RegInm(instr, out, error);

        error = "MOV: combinación no soportada (" +
                std::string(op1.tipo == OP_MEMORIA ? "memoria" : "reg") + ", " +
                std::string(op2.tipo == OP_MEMORIA ? "memoria" : "inm") + ")";
        return false;
    }

    //ADD
    if (instr.mnemonico == "ADD") {
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_REGISTRO)
            return codificarALU_RegReg(instr, out, error, 0x00, 0x01,"ADD");
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_INMEDIATO)
            return codificarALU_RegInm(instr, out, error, 0 ,"ADD");
        error = "ADD: combinación no soportada";
        return false;
    }

    //SUB
    if (instr.mnemonico == "SUB") {
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_REGISTRO)
            return codificarALU_RegReg(instr, out, error, 0x28, 0x29,"SUB");
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_INMEDIATO)
            return codificarALU_RegInm(instr, out, error, 5, "SUB");
        error = "SUB: combinación no soportada";
        return false;
    }

    //CMP
    if (instr.mnemonico == "CMP") {
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_REGISTRO)
            return codificarALU_RegReg(instr, out, error, 0x38, 0x39, "CMP");
        if (op1.tipo == OP_REGISTRO && op2.tipo == OP_INMEDIATO)
            return codificarALU_RegInm(instr, out, error, 7, "CMP");

        error = "CMP: combinación no soportada";
        return false;
    }

    error = "Mnemónico no soportado: " + instr.mnemonico;
    return false;
}

//Funciones de control, proximamente retirar
//Codificando en tandas o lotes
bool codificarPrograma(const std::vector<Instruccion>& instrucciones, ContextoEnsamblado& ctx,
                        std::vector<InstruccionCodificada>& salida, std::vector<std::string>& errores){
    
    bool todoOk = true;

    for (const auto& instr : instrucciones) {
        InstruccionCodificada ic;
        std::string error;

        if (codificarInstruccion(instr, ic, ctx, error)) {
            //Avanzar el contador de localidad por el tamanio real emitido
            ctx.contadorLocalidad += (uint32_t)ic.bytes.size();
            salida.push_back(ic);
        } else {
            errores.push_back("línea " + std::to_string(instr.numeroLinea) +
                              ": " + error);
            todoOk = false;
        }
    }
    return todoOk;
}

void imprimirInstruccionCodificada(const InstruccionCodificada& ic) {
    std::cout << "[codificar] línea " << ic.numeroLinea
              << " (" << ic.mnemonico << "): ";
    for (uint8_t b : ic.bytes) {
        std::printf("%02X ", b);
    }
    std::cout << "\n";
}
