#ifndef LOG_TEXT_H
#define LOG_TEXT_H

#include <string>
#include "rng.h"
using namespace std;

string makeInternalIp(Random& rng);   
string makeExternalIp(Random& rng);   
string makeUserName(Random& rng);    

string normalMessage(Random& rng);

string benignMessage(Random& rng);

string incidentMessage(int type, int depth, int k, int n, Random& rng);

#endif
