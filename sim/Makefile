# Host UI simulator. `make -C sim run` renders every screen and checks the layout.
LVGL := $(abspath ../.pio/libdeps/esp32-3248s035/lvgl)
OUT  := out
CC   := cc
CXX  := c++
DEFS := -DLV_CONF_SKIP=1 -DLV_COLOR_DEPTH=16 -DLV_COLOR_16_SWAP=0 -DLV_USE_QRCODE=1 -DLV_MEM_SIZE=393216 \
        -DLV_FONT_MONTSERRAT_12=1 -DLV_FONT_MONTSERRAT_14=1 -DLV_FONT_MONTSERRAT_16=1 -DLV_FONT_MONTSERRAT_20=1 \
        -DLV_FONT_MONTSERRAT_28=1 -DLV_FONT_MONTSERRAT_48=1 -DLV_USE_LOG=0
CFLAGS := -O1 -w -I$(LVGL) $(DEFS)
LVSRC := $(shell find $(LVGL)/src -name '*.c')
LVOBJ := $(patsubst $(LVGL)/%.c,$(OUT)/lv/%.o,$(LVSRC))

$(OUT)/sim: $(LVOBJ) $(OUT)/ui.o $(OUT)/i18n.o $(OUT)/sim.o
	$(CXX) -o $@ $^
$(OUT)/lv/%.o: $(LVGL)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/ui.o: ../src/ui/ui.cpp ../src/ui/ui.h ../src/ui/model.h
	@mkdir -p $(OUT)
	$(CXX) -std=c++17 -O1 -Wall -Wno-unused-function -I$(LVGL) $(DEFS) -c $< -o $@
$(OUT)/i18n.o: ../src/i18n.cpp
	$(CXX) -std=c++17 -O1 -c $< -o $@
$(OUT)/sim.o: sim.cpp ../src/ui/ui.h
	$(CXX) -std=c++17 -O1 -Wall -I$(LVGL) $(DEFS) -c $< -o $@

run: $(OUT)/sim
	cd .. && sim/$(OUT)/sim sim/$(OUT) each
	@for f in $(OUT)/*.bmp; do sips -s format png $$f --out $${f%.bmp}.png >/dev/null; rm $$f; done
clean:
	rm -rf $(OUT)
