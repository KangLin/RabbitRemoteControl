// Author: Kang Lin <kl222@126.com>

#pragma once

#include "OperateTemplateServer.h"
#include "BackendServer.h"

class CBackendTemplateServer : public CBackendServer
{
    Q_OBJECT
public:
    explicit CBackendTemplateServer(
        COperateTemplateServer *pOperate = nullptr, bool bStopSignal = true);
    virtual ~CBackendTemplateServer() override;

public Q_SLOTS:
    void slotDisconnect(const QString& szIp, const quint16 port) override;

    virtual int WakeUp() override;

    // CBackend interface
protected:
    virtual OnStartReturnValue OnStart() override;
    virtual int OnStop() override;
    virtual int OnProcess() override;
};
