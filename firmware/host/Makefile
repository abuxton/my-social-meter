# Build and run the social battery logic on a desktop, no hardware needed.
#   make test                               run the rule tests
#   make sim SCENARIO=scenarios/party.txt   play a scenario through the meter
CXX ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -O2
LOGIC = ../social_meter/src/meter/SocialBattery.cpp
HEADERS = ../social_meter/src/meter/SocialBattery.h ../social_meter/config.h
SCENARIO ?= scenarios/party.txt

all: test_social_battery simulate

test_social_battery: test_social_battery.cpp $(LOGIC) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ test_social_battery.cpp $(LOGIC)

simulate: simulate.cpp $(LOGIC) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ simulate.cpp $(LOGIC)

test: test_social_battery
	./test_social_battery

sim: simulate
	./simulate $(SCENARIO)

clean:
	rm -f test_social_battery simulate

.PHONY: all test sim clean
