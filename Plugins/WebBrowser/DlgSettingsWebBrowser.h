// Author: Kang Lin <kl222@126.com>

#pragma once

#include <QDialog>
#include <QStandardItemModel>
#include <QWebEngineProfile>

#include "ParameterWebBrowser.h"
#include "ParameterRecordUI.h"
#include "FrmMediaDevices.h"

class CFrmWebBrowser;
namespace Ui {
class CDlgSettingsWebBrowser;
}

class CDlgSettingsWebBrowser : public QDialog
{
    Q_OBJECT

public:
    explicit CDlgSettingsWebBrowser(QWebEngineProfile* pProfile,
                          CParameterWebBrowser* para,
                          QWidget *parent = nullptr);
    ~CDlgSettingsWebBrowser();

public Q_SLOTS:
    virtual void accept() override;
    void on_leHomeUrl_editingFinished();
    void on_pbDownloadFolder_clicked();

private:
    Ui::CDlgSettingsWebBrowser *ui;
    CParameterWebBrowser* m_pPara;
    QStandardItemModel* m_pSearchModel;
    CParameterRecordUI* m_pRecordUI;
    CFrmMediaDevices* m_pMediaDevices;
};
