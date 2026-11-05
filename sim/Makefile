# Host-side simulator + tests for the Cornelius firmware (no Arduino needed).
#
#   make            build everything, run unit tests and the equivalence check
#   make test       unit tests for the decision logic (tests/test_logic.cpp)
#   make equiv      prove the modular firmware == the original week-5 sketch
#   make demo       print a readable summary of every scenario
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter
FW       := ../firmware/cornelius
BUILD    := build
MOCK_SRC := mock/mock.cpp scenarios.cpp main.cpp
INC      := -Imock -I.
SKETCH   := -x c++ -include mock/Arduino.h
SCENARIOS = light_show tunnels_song eaten_dance missing_bot

.PHONY: all test equiv demo clean
all: test equiv

$(BUILD):
	mkdir -p $@

$(BUILD)/cornelius_sim: $(MOCK_SRC) $(wildcard $(FW)/*) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INC) -I$(FW) $(MOCK_SRC) $(FW)/logic.cpp $(FW)/drive.cpp $(FW)/sensing.cpp \
	  $(FW)/comms.cpp $(FW)/display.cpp $(FW)/leds.cpp $(FW)/celebrations.cpp \
	  $(SKETCH) $(FW)/cornelius.ino -o $@

$(BUILD)/original_sim: $(MOCK_SRC) ../archive/week5_final_single_file.ino | $(BUILD)
	$(CXX) $(CXXFLAGS) -Wno-unused-variable $(INC) $(MOCK_SRC) \
	  $(SKETCH) -include original_prototypes.h ../archive/week5_final_single_file.ino -o $@

$(BUILD)/test_logic: ../tests/test_logic.cpp $(FW)/logic.cpp $(FW)/logic.h | $(BUILD)
	$(CXX) $(CXXFLAGS) -I$(FW) ../tests/test_logic.cpp $(FW)/logic.cpp -o $@

test: $(BUILD)/test_logic
	./$(BUILD)/test_logic

equiv: $(BUILD)/cornelius_sim $(BUILD)/original_sim
	@for s in $(SCENARIOS); do \
	  ./$(BUILD)/original_sim  $$s --trace > $(BUILD)/$$s.original.log; \
	  ./$(BUILD)/cornelius_sim $$s --trace > $(BUILD)/$$s.modular.log; \
	  if cmp -s $(BUILD)/$$s.original.log $(BUILD)/$$s.modular.log; then \
	    echo "  identical  $$s  ($$(wc -l < $(BUILD)/$$s.modular.log) hardware events)"; \
	  else echo "  DIFFERENT  $$s"; diff $(BUILD)/$$s.original.log $(BUILD)/$$s.modular.log | head -20; exit 1; fi; \
	done

demo: $(BUILD)/cornelius_sim
	@for s in $(SCENARIOS); do ./$(BUILD)/cornelius_sim $$s; echo; done

clean:
	rm -rf $(BUILD)
