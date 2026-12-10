Ensamblador IA-32.

Objetivo: Tomar un archivo .asm para traducirlo a codigo maquina, representado de forma hexadecimal.

Es destacable mencionar que este ensamblador opera con solamente una lectura, de forma que para hacer la traduccion a codigo maquina el codificador recibe datos del parser que a su vez se lo pide al lexer, y este ultimo hace que la lectura le pase la instruccion. Esto se explicara mas a fondo en la explicacion de cada dependencia. Ademas, se utiliza Backpaching para la resolucion de etiquetas, pudiendo ser con desplazamientos positivos, negativos y etiquetas cruzadas.

Como nota, se usaron varios archivos de cabecera .h para gestionar los prototipos de una manera mas ordenada y modular

Se destaca la arquitectura usada:

   *abrir: 
   Apertura del archivo y salida del mismo
   
   *lectura(lectura.cpp/lectura.h):
   Gestion del archivo de entrada. Le envia al lexer las lineas o instrucciones que solicita, instruccion por instruccion, llevando el control y el conteo exacto del numero de linea actual. Se         detecta el fin de archivo con '\0'

   *lexer(lexer.cpp/lexer.h):
   Dedicado al analisis lexico, convierte las cadenas en Tokens. Toma un linea completa del modulo de lectura y la divide ya sea en mnemonicos, registros, numeros, comas, corchetes, ect. Utiliza       expresiones regulares para identificar numeros decimales y hexadecimales y tablas estaticas para identificar mnemonicos, registros y directivas.

   *parser(parser.cpp/parser.h):
   Encargado del analisis sintactico, construye la estructura de la funcion. Solicita los tokens al lexer y verifica que la sintaxis sea correcta, por ejemplo, que MOV tenga dos operandos separados    por una coma, identifica etiquetas y genera un vector de estructuras llamado Instruccion, listas para su codificacion

   *codificacion(codificacion.cpp/codificacion.h):
   Traduccion a codigo maquina y gestion de la memoria. Toma cada instruccion del parser y genera los bytes correspondientes a los opcodes, prefijos de tamanio y los ModR/M. Usa un contador de         localidad el cual es la direccion de memoria actual y registra las referencias pendientes cuando encuentra un salto a una etiqueta aun no definida.

   *simbolos(simbolos.cpp/simbolos.h):
   Gestion de la tabla de simbolos. Mantiene un diccionario (std::unordered_map) con todas las etiquetas definidas en el programa, guarda nombre, direccion de memoria, si ha sido definida y            utilizada, si no ha sido usada manda un aviso.

   *backpatch(backpatch.cpp/backpatch.h):
   Resolucion de saltos y parches. Al finalizar la codifcacion, recorre todas las referencias pendientes, busca la direccion real de la etiqueta en la tabla de simbolos, calcula el desplazamiento      relativo y escribe esos bytes directamente sobre el vector codigoMaquina en las posiciones correspondientes.

El flujo de manera sencilla sería algo tal que:

   1.Inicio: se abre el archivo .asm.
   2.Parseo: Solicita tokens al lexer hasta que recibe el token de fin de archivo. Se va llenando el vector<Instruccion> instrucciones.
   3.Codificacion: Se itera sobre las instrucciones. Si es una etiqueta se guarda en la tabla de simbolos, si es una instruccion se codifica en bytes y se avanza el contador de direccion.
   4.Concatenacion: Los bytes de cada instruccion se unen en unico vector que sera el codigoMaquina.
   5.Backpatching: Se resuelven los saltos pendientes calculando los desplazamientos relativos y se sobreescribe el vecor codigoMaquina.
   6.Salida: Se imprime en consola el hexadecimal con direcciones de memoria


Para compilarlos juntos debería funcionar con g++ abrir.cpp lectura.cpp lexer.cpp parser.cpp codificacion.cpp simbolos.cpp backpatch.cpp -o ensamblador

y para ejecutar

./ensamblador Prueba.asm

Prueba.asm puede ser cuaquiera de las pruebas que tenemos preparadas

El ensamblador actualmente reconoce:

   8 bits: AL, AH, BL, BH, CL, CH, DL, DH
   16 bits: AX, BX, CX, DX, SI, DI, SP, BP
   32 bits: EAX, EBX, ECX, EDX, ESI, EDI, ESP, EBP

Puede soportar las siguientes instrucciones:

   MOV: reg, reg || reg, imm
   ADD, SUB, CMP: reg,reg || reg, imm
   JMP: hacia adelante y atras

Todavia no soporta:

   Banderas
   Acceso a memoria (Reconoce los corchetes, pero utilizar la memoria no lo soporta todavia ej. MOV EAX[EBX] o MOV [0x1000], EAX)
   Directivas (En proceso, el lexer las identifica, pero no se manejan todavia)
   Salto condicional: JE, JNE, JZ, JNZ, JG, JL
   Llamadas a funciones
   Operaciones de pilas como push y pop
   
Reporta error para los siguientes casos:

   Registros de distintas dimensiones
   Sintaxis invalida
   Simbolos no definidos
   Etiquetas duplicadas
   Uso de memoria
   Inmediatos no validos
   Caracteres no reconocidos
   Desbordamiento de salto (Si JMP intenta saltar a una direccion tan lejana que no cabe en 32 bits, dificil que pase con el alcance del ensamblador, pero fue recomendable)
   
