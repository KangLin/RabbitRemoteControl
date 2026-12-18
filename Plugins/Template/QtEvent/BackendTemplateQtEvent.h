// Author: Kang Lin <kl222@126.com>

#pragma once
#include "Backend.h"
#include "OperateTemplateQtEvent.h"

class CBackendTemplateQtEvent : public CBackend
{
    Q_OBJECT
public:
    explicit CBackendTemplateQtEvent(COperateTemplateQtEvent *pOperate = nullptr, bool bStopSignal = true);
    virtual ~CBackendTemplateQtEvent() override;

    virtual int WakeUp() override;

    // CBackend interface
protected:
    virtual OnStartReturnValue OnStart() override;
    virtual int OnStop() override;
};
