#ifndef SHIFT_SESSION_H
#define SHIFT_SESSION_H

#include <vector>
#include "journal.h"
#include "scoring.h"
using namespace std;

class ShiftSession {
private:
    Journal journal;
    vector<Mark> marks;
    vector<bool> lineMarked;  
    vector<int> lineType;      
    int elapsedMs;      
    int visibleCount;        
    bool started;
    bool finished;   

public:
    ShiftSession();

    void reset(const Journal& newJournal); 
    bool isStarted() const;
    const Journal& getJournal() const;

    void advance(int deltaMs);
    int elapsedMs_() const;
    int elapsedSec() const;
    int remainingSec() const;
    bool isFinished() const;

    int visibleLineCount() const;
    bool isMarked(int lineNumber) const;
    int markedType(int lineNumber) const;  
    const vector<Mark>& getMarks() const;

    void addMark(int lineNumber, int type);

    ShiftResult finish();
};

#endif
