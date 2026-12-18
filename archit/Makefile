CXX := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra -Werror -O2

AST_INC := -Imodules/itp_ast/include
ENV_INC := -Imodules/itp_env/include $(AST_INC)
PARSER_INC := -Imodules/itp_parser/include $(ENV_INC)
AST_OPS_INC := -Imodules/itp_ast_ops/include $(ENV_INC)
EXP_INC := -Imodules/itp_expander/include $(AST_OPS_INC)

BUILD_DIR := build

AST_OBJS := $(BUILD_DIR)/itp_ast/node.o
ENV_OBJS := $(BUILD_DIR)/itp_env/symbol_table.o $(BUILD_DIR)/itp_env/grammar_table.o $(BUILD_DIR)/itp_env/environment_stack.o
PARSER_OBJS := $(BUILD_DIR)/itp_parser/tokenizer.o $(BUILD_DIR)/itp_parser/lexer.o $(BUILD_DIR)/itp_parser/earley_parser.o
AST_OPS_OBJS := $(BUILD_DIR)/itp_ast_ops/color_formatter.o $(BUILD_DIR)/itp_ast_ops/ast_ops.o
EXP_OBJS := $(BUILD_DIR)/itp_expander/expander.o

.PHONY: all test clean

all: $(AST_OBJS) $(ENV_OBJS) $(PARSER_OBJS) $(AST_OPS_OBJS) $(EXP_OBJS)

$(BUILD_DIR)/itp_ast/node.o: modules/itp_ast/src/node.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(AST_INC) -c $< -o $@

$(BUILD_DIR)/itp_env/%.o: modules/itp_env/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(ENV_INC) -c $< -o $@

$(BUILD_DIR)/itp_parser/%.o: modules/itp_parser/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(PARSER_INC) -c $< -o $@

$(BUILD_DIR)/itp_ast_ops/%.o: modules/itp_ast_ops/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(AST_OPS_INC) -c $< -o $@

$(BUILD_DIR)/itp_expander/%.o: modules/itp_expander/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(EXP_INC) -c $< -o $@

$(BUILD_DIR)/test_phase1: tests/test_phase1.cpp $(AST_OBJS) $(ENV_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(ENV_INC) $^ -o $@

$(BUILD_DIR)/test_phase2: tests/test_phase2.cpp $(AST_OBJS) $(ENV_OBJS) $(PARSER_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(PARSER_INC) $^ -o $@

$(BUILD_DIR)/test_phase3: tests/test_phase3.cpp $(AST_OBJS) $(ENV_OBJS) $(PARSER_OBJS) $(AST_OPS_OBJS) $(EXP_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(EXP_INC) $(PARSER_INC) $^ -o $@

test: $(BUILD_DIR)/test_phase1 $(BUILD_DIR)/test_phase2 $(BUILD_DIR)/test_phase3
	./$(BUILD_DIR)/test_phase1
	./$(BUILD_DIR)/test_phase2
	./$(BUILD_DIR)/test_phase3

clean:
	rm -rf $(BUILD_DIR)
