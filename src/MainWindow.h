#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QLabel>
#include <QMessageBox>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <QPalette>
#include <QEvent>
#include <QComboBox>
#include <QToolButton>
#include "NotesManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
protected:
    bool event(QEvent *event) override;

private slots:
    void onNoteSelected();
    void onNewNote();
    void onSaveNote();
    void onDeleteNote();
    void onSearchChanged(const QString& text);
    void onAbout();
    void onSystemThemeChanged();
    void onBoldClicked();
    void onItalicClicked();
    void onUnderlineClicked();
    void onFontSizeChanged(const QString& size);

private:
    void setupUI();
    void setupMenuBar();
    void setupStatusBar();
    void loadNotes();
    void saveCurrentNote();
    void clearEditor();
    void updateNoteList();
    void selectNote(int id);
    int getSelectedNoteId() const;
    bool isSystemThemeDark() const;
    void applyLightTheme();
    void applyDarkTheme();
    void applyTheme(bool isDark);
    
    // UI компоненты
    QWidget* m_centralWidget;
    QSplitter* m_splitter;
    
    // Левая панель - список заметок
    QWidget* m_leftPanel;
    QVBoxLayout* m_leftLayout;
    QLabel* m_sidebarTitle;
    QLineEdit* m_searchEdit;
    QListWidget* m_notesList;
    QPushButton* m_newNoteButton;
    QPushButton* m_deleteNoteButton;
    
    // Правая панель - редактор
    QWidget* m_rightPanel;
    QVBoxLayout* m_rightLayout;
    QLabel* m_titleLabel;
    QLineEdit* m_titleEdit;
    QLabel* m_contentLabel;
    QWidget* m_formatToolbar;
    QHBoxLayout* m_toolbarLayout;
    QToolButton* m_boldButton;
    QToolButton* m_italicButton;
    QToolButton* m_underlineButton;
    QComboBox* m_fontSizeCombo;
    QTextEdit* m_contentEdit;
    QPushButton* m_saveButton;
    
    // Менеджер заметок
    NotesManager* m_notesManager;
    
    // Текущая выбранная заметка
    int m_currentNoteId;
    bool m_isLoading;
    bool m_isDarkTheme;
};

#endif // MAINWINDOW_H
