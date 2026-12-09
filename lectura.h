#pragma once
#include <fstream>
#include <string>

void inicializarLectura(std::ifstream&& stream);
std::string siguienteLinea();

bool esFinDeArchivo(const std::string& linea);

int lineasLeidas();

void cerrarLectura();
