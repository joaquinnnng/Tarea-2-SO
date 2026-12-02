# =====================================================================
# Makefile  --  Tarea 2: Lectores y escritores
# =====================================================================
#   make         compila el ejecutable rw
#   make tsan    compila rw_tsan con ThreadSanitizer (busca carreras)
#   make pruebas compila y ejecuta las pruebas del verificador
#   make clean   borra los ejecutables
# =====================================================================

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread

FUENTES  = rw.cpp monitor_rw.cpp control_atomico_rw.cpp verificador.cpp
HEADERS  = comun.h control_rw.h monitor_rw.h control_atomico_rw.h verificador.h

all: rw

rw: $(FUENTES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(FUENTES) -o rw

# Versión instrumentada con ThreadSanitizer. Es más lenta; usar con K pequeño.
tsan: rw_tsan

rw_tsan: $(FUENTES) $(HEADERS)
	$(CXX) -std=c++17 -O1 -g -Wall -Wextra -pthread -fsanitize=thread $(FUENTES) -o rw_tsan

# Programa de prueba separado (con su propio main).
prueba_verificador: prueba_verificador.cpp verificador.cpp verificador.h comun.h
	$(CXX) $(CXXFLAGS) prueba_verificador.cpp verificador.cpp -o prueba_verificador

pruebas: prueba_verificador
	./prueba_verificador

clean:
	rm -f rw rw_tsan prueba_verificador

.PHONY: all tsan pruebas clean
