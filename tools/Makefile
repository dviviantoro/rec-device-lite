# Host-side tests for the meter profiles. `make -C tools test`
CXX ?= c++
OUT := out

$(OUT)/meter_test: meter_test.cpp ../src/meter_profiles.cpp ../src/meter_profiles.h
	@mkdir -p $(OUT)
	$(CXX) -std=c++17 -Wall -Wextra -Wno-unused-parameter -I../src -o $@ meter_test.cpp ../src/meter_profiles.cpp

test: $(OUT)/meter_test
	./$(OUT)/meter_test
clean:
	rm -rf $(OUT)
