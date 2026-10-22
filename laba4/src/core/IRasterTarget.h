#ifndef LABA4_IRASTERTARGET_H
#define LABA4_IRASTERTARGET_H

class IRasterTarget {
public:
    virtual ~IRasterTarget() {}
    virtual void SetPixel(int x, int y, double intensity) = 0;
};

#endif
