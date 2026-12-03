# Compila o projeto: make
# Compila e executa:  make run
# Apaga o executável: make clean

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
LIBS     = -lglut -lGLU -lGL -lm

raycaster: src/main.cpp src/vec3.h src/intersecao.h src/cena.h src/iluminacao.h
	$(CXX) $(CXXFLAGS) src/main.cpp -o $@ $(LIBS)

run: raycaster
	./raycaster

clean:
	rm -f raycaster

.PHONY: run clean
