// Author: Kang Lin <kl222@126.com>

#include <QFileDialog>
#include <QLoggingCategory>

#if QT_VERSION > QT_VERSION_CHECK(6, 10, 0) && defined(HAVE_EXTENSION)
    #include "FrmExtensionManager.h"
    #include "FrmExtensionStore.h"
#endif
#include "FrmWebBrowser.h"
#include "DlgSettingsWebBrowser.h"
#include "ui_DlgSettingsWebBrowser.h"

static Q_LOGGING_CATEGORY(log, "WebBrowser.Parameter")
CDlgSettingsWebBrowser::CDlgSettingsWebBrowser(QWebEngineProfile *pProfile,
                           CParameterWebBrowser *para,
                           QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::CDlgSettingsWebBrowser)
    , m_pPara(para)
    , m_pSearchModel(nullptr)
    , m_pRecordUI(nullptr)
    , m_pMediaDevices(nullptr)
{
    Q_ASSERT(pProfile);
    Q_ASSERT(m_pPara);
    ui->setupUi(this);
    ui->leName->setText(m_pPara->GetName());
    ui->leHomeUrl->setText(m_pPara->GetHomeUrl());
    if(m_pPara->GetTabUrl().isEmpty() && !m_pPara->GetHomeUrl().isEmpty())
        ui->leTabUrl->setText(m_pPara->GetHomeUrl());
    else
        ui->leTabUrl->setText(m_pPara->GetTabUrl());
    ui->leDownloadFolder->setText(m_pPara->GetDownloadFolder());
    ui->cbDownloadShowWindow->setChecked(m_pPara->GetShowDownloadManager());
    ui->cbDownloadSave->setChecked(m_pPara->GetShowDownloadLocation());
    ui->cbOpenPreious->setChecked(m_pPara->GetOpenPrevious());
    ui->cbClearCookie->setChecked(m_pPara->GetClearCookie());
    ui->cbClearHttpCache->setChecked(m_pPara->GetClearHttpCache());
    ui->cbAutoFillUserPassword->setChecked(m_pPara->GetAutoFillUserAndPassword());
    ui->cbPrintFinishedPrompt->setChecked(m_pPara->GetPromptPrintFinished());

    m_pSearchModel = new QStandardItemModel(this);
    Q_ASSERT(m_pSearchModel);
    auto searchList = m_pPara->GetSearchEngineList();
    foreach(auto i, searchList)
    {
        QStandardItem* item = new QStandardItem(i);
        if(item)
            m_pSearchModel->appendRow(item);
    }
    ui->lstSearchEngine->setModel(m_pSearchModel);
    int index = searchList.indexOf(m_pPara->GetSearchEngine());
    QModelIndex indexModel;
    indexModel = m_pSearchModel->index(index, 0);
    ui->lstSearchEngine->setCurrentIndex(indexModel);

    m_pRecordUI = new CParameterRecordUI(ui->tabWidget);
    if(m_pRecordUI) {
        m_pRecordUI->SetParameter(&m_pPara->m_Record);
        ui->tabWidget->addTab(m_pRecordUI, m_pRecordUI->windowIcon(), m_pRecordUI->windowTitle());
    }

    m_pMediaDevices = new CFrmMediaDevices(true, this);
    if(m_pMediaDevices) {
        m_pMediaDevices->SetParameter(&m_pPara->m_MediaDevices.m_Para);
        ui->tabWidget->addTab(m_pMediaDevices, m_pMediaDevices->windowIcon(), m_pMediaDevices->windowTitle());
    }

#if QT_VERSION > QT_VERSION_CHECK(6, 10, 0) && defined(HAVE_EXTENSION)
    CFrmExtensionManager* pExtension = new CFrmExtensionManager(pProfile);
    if(pExtension)
        ui->tabWidget->addTab(pExtension, pExtension->windowIcon(), pExtension->windowTitle());
    CFrmExtensionStore* pStore = new CFrmExtensionStore();
    if(pStore)
        ui->tabWidget->addTab(pStore, pStore->windowIcon(), pStore->windowTitle());
#endif
}

CDlgSettingsWebBrowser::~CDlgSettingsWebBrowser()
{
    delete ui;
}

void CDlgSettingsWebBrowser::accept()
{
    m_pPara->SetName(ui->leName->text());
    m_pPara->SetHomeUrl(ui->leHomeUrl->text());
    m_pPara->SetTabUrl(ui->leTabUrl->text());
    m_pPara->SetDownloadFolder(ui->leDownloadFolder->text());
    m_pPara->SetShowDownloadManager(ui->cbDownloadShowWindow->isChecked());
    m_pPara->SetShowDownloadLocation(ui->cbDownloadSave->isChecked());
    m_pPara->SetOpenPrevious(ui->cbOpenPreious->isChecked());
    m_pPara->SetClearHttpCache(ui->cbClearHttpCache->isChecked());
    m_pPara->SetClearCookie(ui->cbClearCookie->isChecked());
    m_pPara->SetAutoFillUserAndPassword(ui->cbAutoFillUserPassword->isChecked());
    m_pPara->SetPromptPrintFinished(ui->cbPrintFinishedPrompt->isChecked());
    auto index = ui->lstSearchEngine->currentIndex();
    if(index.isValid()) {
        if(m_pSearchModel) {
            auto search = m_pSearchModel->item(index.row())->text();
            m_pPara->SetSearchEngine(search);
        }
    }

    if(m_pRecordUI) {
        if(!m_pRecordUI->CheckValidity(true)) {
            ui->tabWidget->setCurrentWidget(m_pRecordUI);
            return;
        }

        int nRet = m_pRecordUI->Accept();
        if(nRet)
            return;
    }

    QDialog::accept();
}

void CDlgSettingsWebBrowser::on_leHomeUrl_editingFinished()
{
    if(ui->leTabUrl->text().isEmpty())
        ui->leTabUrl->setText(ui->leHomeUrl->text());
}

void CDlgSettingsWebBrowser::on_pbDownloadFolder_clicked()
{
    QString szDir = ui->leDownloadFolder->text();
    if(szDir.isEmpty())
        szDir = m_pPara->GetDownloadFolder();
    szDir = QFileDialog::getExistingDirectory(this, tr("Download folder"), szDir);
    if(!szDir.isEmpty())
        ui->leDownloadFolder->setText(szDir);
}
