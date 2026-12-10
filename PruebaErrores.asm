;Errores controlados

MOV EAX, BX  ;Distinto tamaño de registro (32 vs 16)
MOV EAX, [EBX] ;Memoria no soportada 

JMP NO_EXISTE ;Etiqueta no definida
ETQ_DUPLICADA:
ETQ_DUPLICADA: ;Etiqueta duplicada