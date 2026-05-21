#pragma once
#include "shape.h"

extern "C" {
    Shape* createShape(const QString& type);
    void destroyShape(Shape* shape);
}