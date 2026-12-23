# Builds the pure game logic for the desktop and runs the tests.
#   make -C test          unit tests
#   make -C test sim      the whole sketch on a mock Arduboy, with screenshots
#   make -C test mc       the Monte Carlo bots (test/mc --help)
G = ../DustNRust
LOGIC = $(G)/track.cpp $(G)/race.cpp $(G)/weapons.cpp $(G)/run.cpp
CXXFLAGS = -std=c++11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all

run: host_test
	./host_test

host_test: $(LOGIC) stub_feedback.cpp host_test.cpp $(G)/*.h
	$(CXX) $(CXXFLAGS) $(LOGIC) stub_feedback.cpp host_test.cpp -o $@

SIM_SRC = $(LOGIC) $(G)/feedback.cpp $(G)/render.cpp $(G)/text.cpp $(G)/save.cpp $(G)/garage.cpp sim.cpp
sim_bin: $(SIM_SRC) $(G)/*.h $(G)/*.ino mock/*.h
	$(CXX) $(CXXFLAGS) -Imock $(SIM_SRC) -o $@

sim: sim_bin
	mkdir -p shots && rm -f shots/*.p?m shots/*.png
	cd .. && ./test/sim_bin
	python3 ../tools/pgm_to_png.py shots

mc: $(LOGIC) stub_feedback.cpp montecarlo.cpp $(G)/*.h
	$(CXX) -std=c++11 -O2 -Wall -Wextra $(MC_FLAGS) $(LOGIC) stub_feedback.cpp montecarlo.cpp -o $@

clean:
	rm -f host_test sim_bin mc

.PHONY: run sim clean
