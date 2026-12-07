# Host-side tests: meter profiles and the offline store. `make -C tools test`
CXX ?= c++
OUT := out
FLAGS := -std=c++17 -Wall -Wextra -Wno-unused-parameter -I../src

$(OUT)/meter_test: meter_test.cpp ../src/meter_profiles.cpp ../src/meter_profiles.h
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -o $@ meter_test.cpp ../src/meter_profiles.cpp

$(OUT)/offline_test: offline_test.cpp ../src/offline_store.cpp ../src/offline_store.h
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -o $@ offline_test.cpp ../src/offline_store.cpp

test: $(OUT)/meter_test $(OUT)/offline_test
	./$(OUT)/meter_test
	./$(OUT)/offline_test
clean:
	rm -rf $(OUT)
