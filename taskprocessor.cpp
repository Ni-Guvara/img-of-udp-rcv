#include "taskprocessor.h"

TaskProcessor::TaskProcessor()
{
    pool_.start(4);
}

TaskProcessor::TaskProcessor(ImageBuffer *data)
{
    imgBuf = data;
}

TaskProcessor::~TaskProcessor()
{
}
