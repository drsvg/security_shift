CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

COMMON = src/record_file.cpp src/scenario.cpp src/scenario_file.cpp \
         src/sha256.cpp src/user.cpp src/user_file.cpp src/auth.cpp \
         src/text_utils.cpp src/query.cpp \
         src/rng.cpp src/log_text.cpp src/journal.cpp src/scoring.cpp \
         src/result.cpp src/result_file.cpp src/result_query.cpp src/default_scenarios.cpp \
         src/shift_session.cpp

test: test_files test_auth test_query test_game test_results test_session

test_files: tests/test_scenario_file.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o test_scenario_file tests/test_scenario_file.cpp $(COMMON)
	./test_scenario_file

test_auth: tests/test_auth.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o test_auth tests/test_auth.cpp $(COMMON)
	./test_auth

test_query: tests/test_query.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o test_query tests/test_query.cpp $(COMMON)
	./test_query

test_game: tests/test_game.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o test_game tests/test_game.cpp $(COMMON)
	./test_game

test_results: tests/test_results.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o test_results tests/test_results.cpp $(COMMON)
	./test_results

test_session: tests/test_session.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o test_session tests/test_session.cpp $(COMMON)
	./test_session

clean:
	rm -f test_scenario_file test_auth test_query test_game test_results test_session *.bin *.tmp

.PHONY: test test_files test_auth test_query test_game test_results test_session clean
