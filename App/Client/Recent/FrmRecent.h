// Author: Kang Lin <kl222@126.com>

#pragma once

#include <QWidget>
#include <QStandardItemModel>
#include <QToolBar>
#include <QTableView>
#include <QToolButton>
#include "Manager.h"
#include "TitleBar.h"
#include "ParameterApp.h"
#include "RecentModel.h"

class MainWindow;

/*!
 * \~chinese 列出存在的连接配置
 *
 * \~english List the connect of be existed
 */
class CFrmRecent : public QWidget, CManager::Handle
{
    Q_OBJECT
    
public:
    explicit CFrmRecent(MainWindow* pMainWindow, CManager* pManager,
                        CParameterApp &parameterApp,
                        bool bDock = false, QWidget *parent = nullptr);
    virtual ~CFrmRecent();

public:
    virtual int onProcess(const QString &id, CPlugin *pPlugin) override;

    RabbitCommon::CTitleBar* m_pDockTitleBar;
    
    [[nodiscard]] int Initial();
    int AddRecent(const CRecentDatabase::RecentItem &item);
    bool UpdateRecent(const CRecentDatabase::RecentItem &item);
    QList<CRecentDatabase::RecentItem> GetRecents(int limit = -1, int offset = 0);

public Q_SLOTS:
    void slotRefresh();

Q_SIGNALS:
    void sigStart(const QString &szFile, bool bOpenSettings = false);
    void sigAddToFavorite(const QString &szFile,
                          const QString& szName,
                          const QString& szDescription,
                          const QIcon& icon);
    /*!
     * \~chinese
     * \brief 用消息对话框(QMessageBox)显示信息
     *
     * \~english
     * \brief Use message box display information
     *
     * \~
     * \see COperate::sigShowMessageBox()
     */
    void sigShowMessageBox(const QString& title, const QString& message,
                                   const QMessageBox::Icon& icon);

private slots:
    void slotEditConnect();
    void slotNew();
    void slotEdit();
    void slotCopy();
    void slotDelete();
    void slotDetail();
    void slotStart();
    void slotCustomContextMenu(const QPoint &pos);
    void slotDoubleClicked(const QModelIndex& index);
    void slotStartByType();
    void slotAddToFavorite();
    void slotExport();
    void slotImport();
    void slotShortCut();

private:
    int InsertItem(COperate* c, QString &szFile);
    QList<QStandardItem*> GetItem(COperate* c, QString &szFile);

private:
    MainWindow* m_pMainWindow;
    QMap<CPlugin::TYPE, QMenu*> m_MenuStartByType;
    CParameterApp &m_ParameterApp;
    QToolBar* m_pToolBar;
    QToolButton* m_ptbOperate;
    QMenu* m_pMenuNew;
    QAction* m_pStart;
    QAction* m_pEditOperate;
    QAction* m_pEdit;
    QAction* m_pCopy;
    QAction* m_pDelete;
    QAction* m_pDetail;
    QAction* m_pRefresh;
    QAction* m_pAddToFavorite;
    QAction* m_pExport;
    QAction* m_pImport;

    QTableView* m_pTableView;
    CRecentDatabase m_Database;
    CRecentModel* m_pModel;
    CManager* m_pManager;
    bool m_bDock;

private:
    void InitialDrop();
    virtual void dragEnterEvent(QDragEnterEvent *event) override;
    virtual void dragMoveEvent(QDragMoveEvent *event) override;
    virtual void dropEvent(QDropEvent *event) override;

    // QObject interface
public:
    virtual bool eventFilter(QObject *watched, QEvent *event) override;
};
