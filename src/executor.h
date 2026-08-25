#pragma once

#include "parser.h"

bool tryRunBuiltin(const Stage& stage, int& exitCode);  // stub: always returns false this pass
void applyRedirections(const Stage& stage);             // open()+dup2()+close() per Redirection, called in-child
int executePipeline(const Pipeline& pipeline);           // returns exit status of last stage
