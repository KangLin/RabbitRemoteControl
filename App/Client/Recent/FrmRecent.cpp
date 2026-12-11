// Author: Kang Lin <kl222@126.com>

#include <QMimeData>
#include <QVBoxLayout>
#include <QDateTime>
#include <QStandardItem>
#include <QDir>
#include <QHeaderView>
#include <QMenu>
#include <QFile>
#include <QMessageBox>
#include <QLoggingCategory>
#include "mainwindow.h"
#include "FrmRecent.h"
#include "RabbitCommonDir.h"

static Q_LOGGING_CATEGORY(log, "App.CFrmRecent")

CFrmRecent::CFrmRecent(
    MainWindow *pMainWindow, CManager *pManager,
    CParameterApp &parameterApp, bool bDock, QWidget *parent)
    : QWidget(parent)
    , m_pMainWindow(pMainWindow)
    , m_ParameterApp(parameterApp)
    , m_pToolBar(nullptr)
    , m_ptbOperate(nullptr)
    , m_pMenuNew(nullptr)
    , m_pModel(nullptr)
    , m_pManager(pManager)
    , m_bDock(bDock)
    , m_pDockTitleBar(nullptr)
    , m_pExport(nullptr)
    , m_pImport(nullptr)
{
    bool check = false;
    //setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_DeleteOnClose);
    setLayout(new QVBoxLayout(this));
    setWindowTitle(tr("Recently list"));

    m_pToolBar = new QToolBar(this);

    m_pStart = m_pToolBar->addAction(
        QIcon::fromTheme("media-playback-start"), tr("Start"),
        this, SLOT(slotStart()));
    m_pStart->setStatusTip(tr("Start"));
    m_pStart->setToolTip(tr("Start"));
    m_pEditOperate = m_pToolBar->addAction(
        QIcon::fromTheme("edit-connect"), tr("Edit and Start"),
        this, SLOT(slotEditConnect()));
    m_pEditOperate->setStatusTip(tr("Edit and Start"));
    m_pEditOperate->setToolTip(tr("Edit and Start"));
    m_pToolBar->addSeparator();

    m_ptbOperate = new QToolButton(m_pToolBar);
    m_ptbOperate->setFocusPolicy(Qt::NoFocus);
    m_ptbOperate->setPopupMode(QToolButton::InstantPopup);
    //m_ptbOperate->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_pMenuNew = new QMenu(tr("New"), this);
    m_pMenuNew->setIcon(QIcon::fromTheme("add"));
    m_ptbOperate->setMenu(m_pMenuNew);
    m_ptbOperate->setIcon(m_pMenuNew->icon());
    m_ptbOperate->setText(tr("New"));
    m_ptbOperate->setToolTip(tr("New"));
    m_ptbOperate->setStatusTip(tr("New"));
    m_pToolBar->addWidget(m_ptbOperate);
    check = connect(&m_ParameterApp, SIGNAL(sigStartByTypeChanged()),
                    this, SLOT(slotStartByType()));
    Q_ASSERT(check);

    m_pEdit = m_pToolBar->addAction(QIcon::fromTheme("edit"), tr("Edit"),
                                    this, SLOT(slotEdit()));
    m_pEdit->setStatusTip(tr("Edit"));
    m_pEdit->setToolTip(tr("Edit"));
    m_pCopy = m_pToolBar->addAction(QIcon::fromTheme("edit-copy"), tr("Copy"),
                                    this, SLOT(slotCopy()));
    m_pCopy->setStatusTip(tr("Copy"));
    m_pCopy->setToolTip(tr("Copy"));
    m_pDelete = m_pToolBar->addAction(
        QIcon::fromTheme("edit-delete"), tr("Delete"),
        this, SLOT(slotDelete()));
    m_pDelete->setToolTip(tr("Delete"));
    m_pDelete->setStatusTip(tr("Delete"));
    m_pDetail = m_pToolBar->addAction(
        QIcon::fromTheme("dialog-information"), tr("Detail"),
        this, SLOT(slotDetail()));
    m_pDetail->setCheckable(true);
    m_pDetail->setChecked(false);
    m_pDetail->setToolTip(tr("Detail"));
    m_pDetail->setStatusTip(tr("Detail"));
    m_pToolBar->addSeparator();
    m_pAddToFavorite = m_pToolBar->addAction(
        QIcon::fromTheme("emblem-favorite"), tr("Add to favorite"),
        this, SLOT(slotAddToFavorite()));
    m_pAddToFavorite->setStatusTip(m_pAddToFavorite->text());
    m_pAddToFavorite->setToolTip(m_pAddToFavorite->text());
    if(m_bDock) {
        m_pRefresh = m_pToolBar->addAction(
            QIcon::fromTheme("view-refresh"),
            tr("Refresh"),
            this, SLOT(slotRefresh()));
        m_pRefresh->setToolTip(tr("Refresh"));
        m_pRefresh->setStatusTip(tr("Refresh"));
    } else {
        QAction* pClose = m_pToolBar->addAction(
            QIcon::fromTheme("window-close"), tr("Close"),
            this, SLOT(close()));
        pClose->setStatusTip(tr("Close"));
        pClose->setToolTip(tr("Close"));
    }
    m_pToolBar->addSeparator();
    m_pImport = m_pToolBar->addAction(QIcon::fromTheme("import"), tr("Import"),
                                      this, &CFrmRecent::slotImport);
    m_pExport = m_pToolBar->addAction(QIcon::fromTheme("export"), tr("Export"),
                                      this, &CFrmRecent::slotExport);

    layout()->addWidget(m_pToolBar);

    if(bDock) {
        m_pDockTitleBar = new RabbitCommon::CTitleBar(parent);
        // Create tools pushbutton in title bar
        QMenu* pMenu = new QMenu(tr("Tools"), m_pDockTitleBar);
        QPushButton* pTools = m_pDockTitleBar->CreateSmallPushButton(
            QIcon::fromTheme("tools"), m_pDockTitleBar);
        pTools->setToolTip(tr("Tools"));
        pTools->setMenu(pMenu);
        QList<QWidget*> lstWidget;
        lstWidget << pTools;
        m_pDockTitleBar->AddWidgets(lstWidget);
        
        pMenu->addAction(m_pStart);
        pMenu->addAction(m_pEditOperate);
        pMenu->addMenu(m_pMenuNew);
        pMenu->addAction(m_pEdit);
        pMenu->addAction(m_pCopy);
        pMenu->addAction(m_pDelete);
        pMenu->addAction(m_pDetail);
        pMenu->addSeparator();
        pMenu->addAction(m_pAddToFavorite);
        pMenu->addAction(m_pRefresh);
        pMenu->addSeparator();
        pMenu->addAction(m_pImport);
        pMenu->addAction(m_pExport);
        pMenu->addSeparator();
        auto pShowToolBar = pMenu->addAction(tr("Show tool bar"), this, [&](){
            QAction* a = (QAction*)sender();
            if(a) {
                m_pToolBar->setVisible(a->isChecked());
                m_ParameterApp.SetDockListRecentShowToolBar(a->isChecked());
                m_ParameterApp.Save();
            }
        });
        pShowToolBar->setCheckable(true);
        pShowToolBar->setChecked(m_ParameterApp.GetDockListRecentShowToolBar());
        m_pToolBar->setVisible(m_ParameterApp.GetDockListRecentShowToolBar());
    }

    Q_ASSERT(m_pManager);
    m_pTableView = new QTableView(this);
    InitialDrop();
    m_pTableView->setContextMenuPolicy(Qt::CustomContextMenu);
    check = connect(m_pTableView,
                    SIGNAL(customContextMenuRequested(const QPoint &)),
                    this, SLOT(slotCustomContextMenu(const QPoint &)));
    Q_ASSERT(check);
    check = connect(m_pTableView, SIGNAL(doubleClicked(const QModelIndex &)),
                    this, SLOT(slotDoubleClicked(const QModelIndex&)));
    Q_ASSERT(check);
    layout()->addWidget(m_pTableView);

    m_pTableView->verticalHeader()->hide();
    m_pTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    if(!m_pDetail->isChecked()) {
        m_pTableView->hideColumn(CRecentModel::ColumnNo::ID);
        m_pTableView->hideColumn(CRecentModel::ColumnNo::File);
    }

    check = connect(&m_ParameterApp, SIGNAL(sigReceiveShortCutChanged()),
                    this, SLOT(slotShortCut()));
    Q_ASSERT(check);
    slotShortCut();
}

CFrmRecent::~CFrmRecent()
{
}

int CFrmRecent::Initial()
{
    if(!m_Database.IsOpen()) {
        bool bRet = false;
        //bRet = m_Database.OpenDatabase(&m_ParameterApp.GetGlobalParameters()->m_Database, "recent_connection");
        bRet = m_Database.SetDatabase(&m_ParameterApp.GetGlobalParameters()->m_DatabaseRemote);
        if(!bRet) return -1;
    }
    m_pModel = new CRecentModel(&m_ParameterApp, &m_Database, m_pTableView);
    m_pTableView->setModel(m_pModel);
    if(m_pTableView->horizontalHeader()) {
        // check = connect(&m_Database, &CRecentDatabase::sigChanged,
        //                 this, &CFrmRecent::slotRefresh);
        // Q_ASSERT(check);
        //必须在 setModel 后,才能应用
        /*第二个参数可以为：
        QHeaderView::Interactive     ：0 用户可设置，也可被程序设置成默认大小
        QHeaderView::Fixed           ：2 用户不可更改列宽
        QHeaderView::Stretch         ：1 根据空间，自动改变列宽，用户与程序不能改变列宽
        QHeaderView::ResizeToContents：3 根据内容改变列宽，用户与程序不能改变列宽
        */
        m_pTableView->horizontalHeader()->setSectionResizeMode(
#if defined(DEBUG) && !defined(Q_OS_ANDROID)
            0,
#endif
            QHeaderView::Interactive);
    }
    //以下设置列宽函数必须要数据加载完成后使用,才能应用
    //See: https://blog.csdn.net/qq_40450386/article/details/86083759
    //m_pTableView->resizeColumnsToContents(); //设置所有列宽度自适应内容

    m_pManager->EnumPlugins(this);
    slotRefresh();
    return 0;
}

int CFrmRecent::AddRecent(const CRecentDatabase::RecentItem &item)
{
    int nRet = m_Database.AddRecent(item);
    slotRefresh();
    return nRet;
}

bool CFrmRecent::UpdateRecent(const CRecentDatabase::RecentItem &item)
{
    bool bRet = m_Database.UpdateRecent(item);
    slotRefresh();
    return bRet;
}

QList<CRecentDatabase::RecentItem> CFrmRecent::GetRecents(int limit, int offset)
{
    return m_Database.GetRecents(limit, offset);
}

void CFrmRecent::slotRefresh()
{
    if(!m_pModel) return;
    m_pModel->refresh(m_ParameterApp.GetRecentMenuMaxCount() << 1);

    //以下设置列宽函数必须要数据加载完成后使用,才能应用
    //See: https://blog.csdn.net/qq_40450386/article/details/86083759
    m_pTableView->resizeColumnsToContents(); //设置所有列宽度自适应内容

    QItemSelectionModel* pSelect = m_pTableView->selectionModel();
    QModelIndexList lstIndex;
    if(pSelect)
        lstIndex = pSelect->selectedRows();
    if(m_pModel->rowCount() > 0 && lstIndex.isEmpty())
    {
        m_pTableView->selectRow(0);
    }
    return;
}

int CFrmRecent::InsertItem(COperate *c, QString& szFile)
{
    CRecentDatabase::RecentItem item;
    item.icon = c->Icon();
    item.szName = c->Name();
    item.szProtocol = c->Protocol();
    item.szType = c->GetTypeName();
    item.SetFile(szFile);
    m_pModel->addItem(item);

    m_pTableView->selectRow(0);
    return 0;
}

void CFrmRecent::slotStartByType()
{
    qDebug(log) << Q_FUNC_INFO;
    auto m = m_pMenuNew->actions();
    foreach(auto a, m) {
        a->deleteLater();
    }
    foreach (auto a, m_MenuStartByType) {
        a->deleteLater();
    }
    m_pMenuNew->clear();
    m_MenuStartByType.clear();
    m_pManager->EnumPlugins(this);
}

int CFrmRecent::onProcess(const QString &id, CPlugin *pPlugin)
{
    // Connect menu and toolbar
    QMenu* m = m_pMenuNew;
    if(m_ParameterApp.GetStartByType()) {
        auto it = m_MenuStartByType.find(pPlugin->Type());
        if(it == m_MenuStartByType.end()) {
            m = new QMenu(pPlugin->TypeName(pPlugin->Type()), m_pMenuNew);
            m_MenuStartByType[pPlugin->Type()] = m;
            m_pMenuNew->addMenu(m);
        } else
            m = *it;
    }
    // Start menu and toolbar
    QAction* p = m_pMainWindow->GetStartAction(m, pPlugin);
    bool check = connect(p, SIGNAL(triggered()), this, SLOT(slotNew()));
    Q_ASSERT(check);
    return 0;
}

void CFrmRecent::slotNew()
{
    QAction* pAction = dynamic_cast<QAction*>(this->sender());
    if(!pAction || pAction->data().toString().isEmpty())
        return;
    COperate* pOperate = m_pManager->CreateOperate(pAction->data().toString());
    if(nullptr == pOperate) return;

    int nRet = pOperate->OpenDialogSettings(this);
    switch(nRet)
    {
    case QDialog::Rejected:
        break;
    case QDialog::Accepted:
    {
        QString szFile = pOperate->GetSettingsFile();
        QDir d;
        if(d.exists(szFile)) {
            QMessageBox::StandardButton ret
                = QMessageBox::warning(
                    this, tr("Warning"),
                    tr("The file is exists. whether to overwrite it?\nFile: %1").arg(szFile),
                    QMessageBox::StandardButton::Ok | QMessageBox::StandardButton::No,
                    QMessageBox::StandardButton::No);
            if(QMessageBox::StandardButton::Ok != ret)
            {
                break;
            }
        }

        int nRet = 0;
        bool bRet = QMetaObject::invokeMethod(
            m_pMainWindow,
            "Start",
            Qt::DirectConnection,
            Q_RETURN_ARG(int, nRet),
            Q_ARG(COperate*, pOperate),
            Q_ARG(bool, false),
            Q_ARG(QString, szFile)
            );
        if(!bRet)
            qCritical(log) << "Failed to call MainWindow::Start()";
        return;
    }
    }

    m_pManager->DeleteOperate(pOperate);
}

void CFrmRecent::slotEdit()
{
    QItemSelectionModel* pSelect = m_pTableView->selectionModel();
    QModelIndexList lstIndex = pSelect->selectedRows();
    foreach(auto index, lstIndex)
    {
        auto item = m_pModel->getItem(index);
        QString szFile = item.GetFile();
        if(szFile.isEmpty()) continue;
        COperate* pOperate = m_pManager->LoadOperate(szFile);
        int nRet = pOperate->OpenDialogSettings(this);
        switch(nRet)
        {
        case QDialog::Rejected:
            break;
        case QDialog::Accepted:
            m_pManager->SaveOperate(pOperate);
            break;
        }
        m_pManager->DeleteOperate(pOperate);
    }
}

void CFrmRecent::slotEditConnect()
{
    QItemSelectionModel* pSelect = m_pTableView->selectionModel();
    QModelIndexList lstIndex = pSelect->selectedRows();
    foreach(auto index, lstIndex)
    {
        auto item = m_pModel->getItem(index);
        QString szFile = item.GetFile();
        if(szFile.isEmpty()) continue;
        COperate* c = m_pManager->LoadOperate(szFile);
        int nRet = c->OpenDialogSettings(this);
        switch(nRet)
        {
        case QDialog::Rejected:
            break;
        case QDialog::Accepted:
            m_pManager->SaveOperate(c);
            emit sigStart(szFile);
            break;
        }
        m_pManager->DeleteOperate(c);
    }
    if(!m_bDock)
        close();
}

void CFrmRecent::slotCopy()
{
    QItemSelectionModel* pSelect = m_pTableView->selectionModel();
    QModelIndexList lstIndex = pSelect->selectedRows();
    foreach(auto index, lstIndex)
    {
        auto item = m_pModel->getItem(index);
        QString szFile = item.GetFile();
        if(szFile.isEmpty()) continue;
        COperate* pOperate = m_pManager->LoadOperate(szFile);

        bool bExit = true;
        do {
            bExit = true;
            int nRet = pOperate->OpenDialogSettings(this);
            switch(nRet)
            {
            case QDialog::Rejected:
                break;
            case QDialog::Accepted:
            {
                szFile = RabbitCommon::CDir::Instance()->GetDirUserData()
                    + QDir::separator()
                    + pOperate->Id()
                    + ".rrc";
                QDir d(szFile);
                if(d.exists(szFile)) {
                    QMessageBox::StandardButton r
                        = QMessageBox::warning(
                            this,
                            tr("Warning"),
                            tr("The file is exists. whether to overwrite it?"
                               " If select No, please modify the name."),
                            QMessageBox::StandardButton::Ok
                                | QMessageBox::StandardButton::No
                                | QMessageBox::StandardButton::Cancel,
                            QMessageBox::StandardButton::No);
                    if(QMessageBox::StandardButton::No == r)
                    {
                        bExit = false;
                        break;
                    }
                    if(QMessageBox::StandardButton::Cancel == r)
                        break;
                }

                int nRet = 0;
                bool bRet = QMetaObject::invokeMethod(
                    m_pMainWindow,
                    "Start",
                    Qt::DirectConnection,
                    Q_RETURN_ARG(int, nRet),
                    Q_ARG(COperate*, pOperate),
                    Q_ARG(bool, false),
                    Q_ARG(QString, szFile)
                    );
                if(!bRet)
                    qCritical(log) << "Failed to call MainWindow::Start()";
                return;
            }
            }

        } while(1 && !bExit);

        m_pManager->DeleteOperate(pOperate);
    }
}

void CFrmRecent::slotDelete()
{
    if(!m_pModel || !m_pTableView) return;
    QItemSelectionModel* pSelect = m_pTableView->selectionModel();
    QModelIndexList lstIndex = pSelect->selectedRows();
    foreach(auto index, lstIndex)
    {
        /*
        auto item = m_pModel->getItem(index);
        QString szFile = item.szFile;
        if(szFile.isEmpty()) continue;
        QDir d(szFile);
        if(d.remove(szFile)) //*/
            m_pModel->removeRow(index.row());
    }
    slotRefresh();
}

void CFrmRecent::slotStart()
{
    if(!m_pModel || !m_pTableView) return;
    QItemSelectionModel* pSelect = m_pTableView->selectionModel();
    QModelIndexList lstIndex = pSelect->selectedRows();
    foreach(auto index, lstIndex)
    {
        auto item = m_pModel->getItem(index);
        QString szFile = item.GetFile();
        if(szFile.isEmpty()) continue;
        emit sigStart(szFile);
    }
    if(!m_bDock) close();
}

void CFrmRecent::slotDetail()
{
    if(!m_pDetail || !m_pTableView) return;
    if(m_pDetail->isChecked()) {
        m_pTableView->showColumn(CRecentModel::ColumnNo::ID);
        m_pTableView->showColumn(CRecentModel::ColumnNo::File);
    } else {
        m_pTableView->hideColumn(CRecentModel::ColumnNo::ID);
        m_pTableView->hideColumn(CRecentModel::ColumnNo::File);
    }
}

void CFrmRecent::slotCustomContextMenu(const QPoint &pos)
{
    QMenu menu(this);
    
    menu.addAction(m_pStart);
    menu.addAction(m_pStart);
    menu.addSeparator();
    menu.addMenu(m_pMenuNew);
    menu.addAction(m_pEdit);
    menu.addAction(m_pCopy);
    menu.addAction(m_pDelete);
    menu.addSeparator();
    menu.addAction(m_pAddToFavorite);
    menu.addSeparator();
    menu.addAction(m_pImport);
    menu.addAction(m_pExport);
    if(m_bDock)
        menu.addAction(m_pRefresh);

    menu.exec(mapToGlobal(pos));
}

void CFrmRecent::slotDoubleClicked(const QModelIndex& index)
{
    if(!m_pModel) return;
    if(!index.isValid()) return;
    auto item = m_pModel->getItem(index);
    QString szFile = item.GetFile();
    if(szFile.isEmpty()) return;
    emit sigStart(szFile);
    if(!m_bDock) close();
}

void CFrmRecent::slotAddToFavorite()
{
    QItemSelectionModel* pSelect = m_pTableView->selectionModel();
    QModelIndexList lstIndex = pSelect->selectedRows();
    foreach(auto index, lstIndex)
    {
        if(!index.isValid()) continue;
        auto item = m_pModel->getItem(index);
        QFileInfo fi(item.GetFile());
        if(0 == item.id || item.GetFile().isEmpty() || !fi.exists()) continue;
        QString szName = item.szName;
        QIcon icon = item.icon;
        QString szDescription = item.szDescription;
        QString szFile = item.GetFile();
        emit sigAddToFavorite(szFile, szName, szDescription, icon);
    }
}

void CFrmRecent::slotImport()
{
    QString filename = QFileDialog::getOpenFileName(
        this, tr("Import recent"),
        RabbitCommon::CDir::Instance()->GetDirUserDocument(),
        tr("JSON (*.json)"));

    if (!filename.isEmpty()) {
        QFileInfo fi(filename);
        if(0 == fi.suffix().compare("json", Qt::CaseInsensitive)) {
            if (m_Database.ImportFromJsonFile(filename)) {
                slotRefresh();
                QMessageBox::information(
                    this, tr("Success"),
                    tr("Successfully imported recent from json file"));
            } else {
                QString szErr = tr("Failed to import recent from json file: %1").arg(filename) + "\n";
                if(!m_Database.GetError().isEmpty())
                    szErr += "\n" + tr("Error: ") + m_Database.GetError();
                QMessageBox::critical(this, tr("Failure"), szErr);
            }
            return;
        }
    }
}

void CFrmRecent::slotExport()
{
    QString filename = QFileDialog::getSaveFileName(
        this, tr("Export recent"),
        RabbitCommon::CDir::Instance()->GetDirUserDocument(),
        tr("JSON (*.json)"));

    if (!filename.isEmpty()) {
        QFileInfo fi(filename);
        if(0 == fi.suffix().compare("json", Qt::CaseInsensitive)) {
            if (m_Database.ExportToJsonFile(filename)) {
                QMessageBox::information(
                    this, tr("Success"),
                    tr("Successfully exported recent to json file"));
            } else {
                QString szErr = tr("Failed to export recent to json file: %1").arg(filename) + "\n";
                if(!m_Database.GetError().isEmpty())
                    szErr += "\n" + tr("Error: ") + m_Database.GetError();
                QMessageBox::critical(this, tr("Failure"), szErr);
            }
            return;
        }
    }
}

void CFrmRecent::InitialDrop()
{
    if(!m_pTableView || !m_pTableView->viewport())
        return;
    m_pTableView->viewport()->installEventFilter(this);
    m_pTableView->setAcceptDrops(true);
    //m_pTableView->setDragEnabled(true);
    m_pTableView->setDragDropMode(QTreeView::DropOnly);
    m_pTableView->setDefaultDropAction(Qt::MoveAction);
    m_pTableView->setDropIndicatorShown(true);
}

void CFrmRecent::dragEnterEvent(QDragEnterEvent *event)
{
    //qDebug(log) << Q_FUNC_INFO;
    auto urls = event->mimeData()->urls();
    if(event->mimeData()->hasUrls() && urls.length() == 1) {
        //qDebug(log) << event->mimeData()->urls();
        foreach(auto url, urls) {
            if(url.isLocalFile()
                && QFileInfo(url.toLocalFile()).suffix().toLower() == "json") {
                event->acceptProposedAction();
                return;
            }
        }
        return;
    }
}

void CFrmRecent::dragMoveEvent(QDragMoveEvent *event)
{
    //qDebug(log) << Q_FUNC_INFO;
}

void CFrmRecent::dropEvent(QDropEvent *event)
{
    //qDebug(log) << Q_FUNC_INFO;
    bool bRet = false;
    auto urls = event->mimeData()->urls();
    foreach(auto url, urls)
    {
        if(url.isLocalFile()
            && QFileInfo(url.toLocalFile()).suffix().toLower() == "json") {
            bRet = true;
            QString filename = url.toLocalFile();
            if (m_Database.ImportFromJsonFile(filename)) {
                slotRefresh();
                emit sigShowMessageBox(tr("Success"),
                                       tr("Successfully imported recent from json file"),
                                       QMessageBox::Information);
            } else {
                QString szErr = tr("Failed to import recent from json file: %1").arg(filename) + "\n";
                if(!m_Database.GetError().isEmpty())
                    szErr += "\n" + tr("Error: ") + m_Database.GetError();
                emit sigShowMessageBox(tr("Failure"), szErr, QMessageBox::Critical);
            }
        }
    }
    if(bRet)
        event->accept();
    else
        event->ignore();
}

bool CFrmRecent::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_pTableView->viewport()) {
        //qDebug(log) << Q_FUNC_INFO << "Viewport event:" << event->type();
        switch (event->type()) {
        case QEvent::DragEnter:
            dragEnterEvent(static_cast<QDragEnterEvent*>(event));
            return true;
        case QEvent::DragMove:
            dragMoveEvent(static_cast<QDragMoveEvent*>(event));
            return true;
        case QEvent::Drop:
            dropEvent(static_cast<QDropEvent*>(event));
            return true;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void CFrmRecent::slotShortCut()
{
    if(!m_pTableView || !m_pToolBar || !m_pDockTitleBar)
        return;
    if(m_ParameterApp.GetReceiveShortCut()) {
        setFocusPolicy(Qt::WheelFocus);
        m_pToolBar->setFocusPolicy(Qt::WheelFocus);
        m_pDockTitleBar->setFocusPolicy(Qt::WheelFocus);
        m_pTableView->setFocusPolicy(Qt::WheelFocus);
    } else {
        setFocusPolicy(Qt::ClickFocus);
        m_pToolBar->setFocusPolicy(Qt::ClickFocus);
        m_pDockTitleBar->setFocusPolicy(Qt::ClickFocus);
        m_pTableView->setFocusPolicy(Qt::ClickFocus);
    }
}
