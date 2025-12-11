#include "MainWindow.h"
#include <QApplication>
#include <QScreen>
#include <QStyleHints>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QFont>
#include <QtGlobal>
#include <QRegularExpression>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_notesManager(new NotesManager())
    , m_currentNoteId(-1)
    , m_isLoading(false)
    , m_isDarkTheme(false) {
    
    // Определяем системную тему
    m_isDarkTheme = isSystemThemeDark();
    
    setupUI();
    setupMenuBar();
    setupStatusBar();
    loadNotes();
    
    // Применяем тему
    applyTheme(m_isDarkTheme);
    
    setWindowTitle("Заметки");
    resize(1200, 800);
    
    // Центрируем окно на экране
    QScreen *screen = QApplication::primaryScreen();
    if (screen) {
        QRect screenGeometry = screen->geometry();
        int x = (screenGeometry.width() - width()) / 2;
        int y = (screenGeometry.height() - height()) / 2;
        move(x, y);
    }
}

MainWindow::~MainWindow() {
    // Сохраняем текущую заметку перед закрытием
    saveCurrentNote();
    
    // Сохраняем все заметки в файл (дополнительная гарантия сохранения)
    if (m_notesManager) {
        m_notesManager->saveToFile();
        delete m_notesManager;
    }
}

bool MainWindow::event(QEvent *event) {
    if (event->type() == QEvent::ApplicationPaletteChange) {
        onSystemThemeChanged();
        return true;
    }
    return QMainWindow::event(event);
}

bool MainWindow::isSystemThemeDark() const {
    // Для Qt 6.5+ используем QStyleHints::colorScheme
    #if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        if (QApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark) {
            return true;
        }
    #endif
    
    // Для более старых версий Qt проверяем яркость палитры
    QPalette palette = QApplication::palette();
    QColor windowColor = palette.color(QPalette::Window);
    
    // Если яркость фона меньше 128, считаем тему темной
    return windowColor.lightness() < 128;
}

void MainWindow::setupUI() {
    // Создаем виджеты без стилей - стили будут применены в applyTheme
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    
    m_splitter = new QSplitter(Qt::Horizontal, this);
    
    // Левая панель - список заметок
    m_leftPanel = new QWidget();
    m_leftLayout = new QVBoxLayout(m_leftPanel);
    m_leftLayout->setContentsMargins(16, 16, 16, 16);
    m_leftLayout->setSpacing(12);
    
    // Заголовок панели
    m_sidebarTitle = new QLabel("Заметки", m_leftPanel);
    
    m_searchEdit = new QLineEdit(m_leftPanel);
    m_searchEdit->setPlaceholderText("🔍 Поиск заметок...");
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::onSearchChanged);
    
    m_notesList = new QListWidget(m_leftPanel);
    m_notesList->setAlternatingRowColors(false);
    connect(m_notesList, &QListWidget::itemSelectionChanged, this, &MainWindow::onNoteSelected);
    
    // Кнопки в горизонтальном layout
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);
    
    m_newNoteButton = new QPushButton("➕ Новая", m_leftPanel);
    connect(m_newNoteButton, &QPushButton::clicked, this, &MainWindow::onNewNote);
    
    m_deleteNoteButton = new QPushButton("🗑️ Удалить", m_leftPanel);
    connect(m_deleteNoteButton, &QPushButton::clicked, this, &MainWindow::onDeleteNote);
    
    buttonLayout->addWidget(m_newNoteButton);
    buttonLayout->addWidget(m_deleteNoteButton);
    
    m_leftLayout->addWidget(m_sidebarTitle);
    m_leftLayout->addWidget(m_searchEdit);
    m_leftLayout->addWidget(m_notesList, 1);
    m_leftLayout->addLayout(buttonLayout);
    
    // Правая панель - редактор
    m_rightPanel = new QWidget();
    m_rightLayout = new QVBoxLayout(m_rightPanel);
    m_rightLayout->setContentsMargins(32, 32, 32, 32);
    m_rightLayout->setSpacing(20);
    
    m_titleLabel = new QLabel("Заголовок", m_rightPanel);
    
    m_titleEdit = new QLineEdit(m_rightPanel);
    m_titleEdit->setPlaceholderText("Введите заголовок заметки...");
    
    m_contentLabel = new QLabel("Содержание", m_rightPanel);
    
    // Панель инструментов форматирования
    m_formatToolbar = new QWidget(m_rightPanel);
    m_toolbarLayout = new QHBoxLayout(m_formatToolbar);
    m_toolbarLayout->setContentsMargins(0, 0, 0, 0);
    m_toolbarLayout->setSpacing(8);
    
    // Кнопка "Жирный"
    m_boldButton = new QToolButton(m_formatToolbar);
    m_boldButton->setText("B");
    m_boldButton->setCheckable(true);
    m_boldButton->setToolTip("Жирный текст");
    QFont boldFont = m_boldButton->font();
    boldFont.setBold(true);
    m_boldButton->setFont(boldFont);
    connect(m_boldButton, &QToolButton::clicked, this, &MainWindow::onBoldClicked);
    
    // Кнопка "Курсив"
    m_italicButton = new QToolButton(m_formatToolbar);
    m_italicButton->setText("I");
    m_italicButton->setCheckable(true);
    m_italicButton->setToolTip("Курсив");
    QFont italicFont = m_italicButton->font();
    italicFont.setItalic(true);
    m_italicButton->setFont(italicFont);
    connect(m_italicButton, &QToolButton::clicked, this, &MainWindow::onItalicClicked);
    
    // Кнопка "Подчёркнутый"
    m_underlineButton = new QToolButton(m_formatToolbar);
    m_underlineButton->setText("U");
    m_underlineButton->setCheckable(true);
    m_underlineButton->setToolTip("Подчёркнутый текст");
    QFont underlineFont = m_underlineButton->font();
    underlineFont.setUnderline(true);
    m_underlineButton->setFont(underlineFont);
    connect(m_underlineButton, &QToolButton::clicked, this, &MainWindow::onUnderlineClicked);
    
    // Выпадающий список размера шрифта
    m_fontSizeCombo = new QComboBox(m_formatToolbar);
    m_fontSizeCombo->setEditable(true);
    m_fontSizeCombo->addItem("12", 12);
    m_fontSizeCombo->addItem("15", 15);
    m_fontSizeCombo->addItem("18", 18);
    m_fontSizeCombo->addItem("24", 24);
    m_fontSizeCombo->addItem("36", 36);
    m_fontSizeCombo->addItem("48", 48);
    m_fontSizeCombo->setCurrentIndex(1); // По умолчанию "15"
    m_fontSizeCombo->setToolTip("Размер шрифта (пиксели)");
    connect(m_fontSizeCombo, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
            this, &MainWindow::onFontSizeChanged);
    
    m_toolbarLayout->addWidget(m_boldButton);
    m_toolbarLayout->addWidget(m_italicButton);
    m_toolbarLayout->addWidget(m_underlineButton);
    m_toolbarLayout->addWidget(m_fontSizeCombo);
    m_toolbarLayout->addStretch();
    
    m_contentEdit = new QTextEdit(m_rightPanel);
    m_contentEdit->setPlaceholderText("Начните писать вашу заметку...");
    
    // Подключаем сигнал изменения курсора для обновления состояния кнопок
    connect(m_contentEdit, &QTextEdit::cursorPositionChanged, this, [this]() {
        QTextCursor cursor = m_contentEdit->textCursor();
        QTextCharFormat format = cursor.charFormat();
        
        // Обновляем состояние кнопок в соответствии с форматированием в позиции курсора
        m_boldButton->setChecked(format.fontWeight() == QFont::Bold);
        m_italicButton->setChecked(format.fontItalic());
        m_underlineButton->setChecked(format.fontUnderline());
        
        // Обновляем размер шрифта в комбобоксе
        QFont font = format.font();
        int fontSize = font.pixelSize();
        if (fontSize <= 0) {
            // Если размер не установлен в пикселях, пробуем получить из пунктов и конвертировать
            qreal pointSize = font.pointSizeF();
            if (pointSize > 0) {
                // Примерное преобразование: 1 пункт ≈ 1.33 пикселя (при 96 DPI)
                fontSize = static_cast<int>(pointSize * 1.33);
            } else {
                fontSize = 15; // Значение по умолчанию
            }
        }
        
        // Обновляем текст в комбобоксе с текущим размером шрифта
        // Если размер совпадает с одним из предустановленных, выбираем его
        int closestIndex = -1;
        int minDiff = 999;
        for (int i = 0; i < m_fontSizeCombo->count(); ++i) {
            int itemSize = m_fontSizeCombo->itemData(i).toInt();
            int diff = qAbs(fontSize - itemSize);
            if (diff < minDiff) {
                minDiff = diff;
                closestIndex = i;
            }
        }
        
        // Если размер точно совпадает с одним из предустановленных, выбираем его
        if (minDiff == 0 && closestIndex >= 0) {
            m_fontSizeCombo->setCurrentIndex(closestIndex);
        } else {
            // Иначе устанавливаем текст напрямую
            m_fontSizeCombo->setEditText(QString::number(fontSize));
        }
    });
    
    // Кнопка сохранения в горизонтальном layout справа
    QHBoxLayout* saveButtonLayout = new QHBoxLayout();
    saveButtonLayout->addStretch();
    
    m_saveButton = new QPushButton("💾 Сохранить", m_rightPanel);
    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::onSaveNote);
    
    saveButtonLayout->addWidget(m_saveButton);
    
    m_rightLayout->addWidget(m_titleLabel);
    m_rightLayout->addWidget(m_titleEdit);
    m_rightLayout->addWidget(m_contentLabel);
    m_rightLayout->addWidget(m_formatToolbar);
    m_rightLayout->addWidget(m_contentEdit, 1);
    m_rightLayout->addLayout(saveButtonLayout);
    
    // Добавляем панели в splitter
    m_splitter->addWidget(m_leftPanel);
    m_splitter->addWidget(m_rightPanel);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 2);
    m_splitter->setSizes({320, 680});
    
    QHBoxLayout* mainLayout = new QHBoxLayout(m_centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(m_splitter);
    
    // Стили будут применены в applyTheme
}

void MainWindow::applyLightTheme() {
    applyTheme(false);
}

void MainWindow::applyDarkTheme() {
    applyTheme(true);
}

void MainWindow::applyTheme(bool isDark) {
    m_isDarkTheme = isDark;
    
    if (isDark) {
        // Темная тема
        setStyleSheet(
            "QMainWindow {"
            "    background-color: #1e1e1e;"
            "}"
            "QMenuBar {"
            "    background-color: #2d2d2d;"
            "    border-bottom: 1px solid #404040;"
            "    padding: 4px;"
            "    font-size: 13px;"
            "    color: #e0e0e0;"
            "}"
            "QMenuBar::item {"
            "    padding: 6px 12px;"
            "    border-radius: 4px;"
            "    color: #e0e0e0;"
            "}"
            "QMenuBar::item:selected {"
            "    background-color: #404040;"
            "}"
            "QMenu {"
            "    background-color: #2d2d2d;"
            "    border: 1px solid #404040;"
            "    border-radius: 8px;"
            "    padding: 4px;"
            "    color: #e0e0e0;"
            "}"
            "QMenu::item {"
            "    padding: 8px 24px;"
            "    border-radius: 4px;"
            "    color: #e0e0e0;"
            "}"
            "QMenu::item:selected {"
            "    background-color: #404040;"
            "    color: #64b5f6;"
            "}"
            "QStatusBar {"
            "    background-color: #2d2d2d;"
            "    border-top: 1px solid #404040;"
            "    color: #b0b0b0;"
            "    font-size: 12px;"
            "}"
        );
        
        m_centralWidget->setStyleSheet("background-color: #1e1e1e;");
        
        m_splitter->setStyleSheet(
            "QSplitter::handle {"
            "    background-color: #404040;"
            "    width: 1px;"
            "}"
            "QSplitter::handle:hover {"
            "    background-color: #505050;"
            "}"
        );
        
        m_leftPanel->setStyleSheet(
            "QWidget {"
            "    background-color: #252525;"
            "    border-right: 1px solid #404040;"
            "}"
        );
        
        // Заголовок панели
        if (m_sidebarTitle) {
            m_sidebarTitle->setStyleSheet(
                "QLabel {"
                "    font-size: 24px;"
                "    font-weight: bold;"
                "    color: #e0e0e0;"
                "    padding: 8px 0px;"
                "    background: transparent;"
                "}"
            );
        }
        
        m_searchEdit->setStyleSheet(
            "QLineEdit {"
            "    padding: 12px 16px;"
            "    font-size: 14px;"
            "    border: 2px solid #404040;"
            "    border-radius: 12px;"
            "    background-color: #2d2d2d;"
            "    color: #e0e0e0;"
            "}"
            "QLineEdit:focus {"
            "    border: 2px solid #64b5f6;"
            "    background-color: #353535;"
            "}"
            "QLineEdit:hover {"
            "    border: 2px solid #505050;"
            "}"
        );
        
        m_notesList->setStyleSheet(
            "QListWidget {"
            "    background-color: transparent;"
            "    border: none;"
            "    outline: none;"
            "    font-size: 14px;"
            "    color: #e0e0e0;"
            "}"
            "QListWidget::item {"
            "    background-color: #2d2d2d;"
            "    border: none;"
            "    border-radius: 8px;"
            "    padding: 12px 16px;"
            "    margin: 4px 0px;"
            "    color: #e0e0e0;"
            "    min-height: 24px;"
            "}"
            "QListWidget::item:hover {"
            "    background-color: #353535;"
            "    color: #64b5f6;"
            "}"
            "QListWidget::item:selected {"
            "    background-color: #64b5f6;"
            "    color: #ffffff;"
            "    font-weight: 500;"
            "}"
            "QListWidget::item:selected:hover {"
            "    background-color: #5a9fd4;"
            "}"
        );
        
        m_newNoteButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #64b5f6;"
            "    color: white;"
            "    padding: 12px 20px;"
            "    border: none;"
            "    border-radius: 10px;"
            "    font-size: 14px;"
            "    font-weight: 500;"
            "    min-height: 20px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #5a9fd4;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #4a8fc4;"
            "}"
        );
        
        m_deleteNoteButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #e57373;"
            "    color: white;"
            "    padding: 12px 20px;"
            "    border: none;"
            "    border-radius: 10px;"
            "    font-size: 14px;"
            "    font-weight: 500;"
            "    min-height: 20px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #ef5350;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #d32f2f;"
            "}"
            "QPushButton:disabled {"
            "    background-color: #404040;"
            "    color: #808080;"
            "}"
        );
        
        m_rightPanel->setStyleSheet("QWidget { background-color: #1e1e1e; }");
        
        m_titleLabel->setStyleSheet(
            "QLabel {"
            "    font-size: 12px;"
            "    font-weight: 600;"
            "    color: #b0b0b0;"
            "    text-transform: uppercase;"
            "    letter-spacing: 0.5px;"
            "    padding: 0px 4px;"
            "}"
        );
        
        m_titleEdit->setStyleSheet(
            "QLineEdit {"
            "    padding: 16px 20px;"
            "    font-size: 24px;"
            "    font-weight: 600;"
            "    border: 2px solid #404040;"
            "    border-radius: 12px;"
            "    background-color: #252525;"
            "    color: #e0e0e0;"
            "}"
            "QLineEdit:focus {"
            "    border: 2px solid #64b5f6;"
            "    background-color: #2d2d2d;"
            "}"
            "QLineEdit:hover {"
            "    border: 2px solid #505050;"
            "}"
        );
        
        m_contentLabel->setStyleSheet(
            "QLabel {"
            "    font-size: 12px;"
            "    font-weight: 600;"
            "    color: #b0b0b0;"
            "    text-transform: uppercase;"
            "    letter-spacing: 0.5px;"
            "    padding: 0px 4px;"
            "}"
        );
        
        m_formatToolbar->setStyleSheet(
            "QWidget {"
            "    background-color: #252525;"
            "    border: 2px solid #404040;"
            "    border-radius: 12px;"
            "    padding: 8px 12px;"
            "}"
        );
        
        m_boldButton->setStyleSheet(
            "QToolButton {"
            "    background-color: #2d2d2d;"
            "    border: 1px solid #404040;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 32px;"
            "    min-height: 32px;"
            "    font-size: 16px;"
            "    font-weight: bold;"
            "    color: #e0e0e0;"
            "}"
            "QToolButton:hover {"
            "    background-color: #353535;"
            "    border: 1px solid #505050;"
            "}"
            "QToolButton:checked {"
            "    background-color: #64b5f6;"
            "    border: 1px solid #64b5f6;"
            "    color: #ffffff;"
            "}"
            "QToolButton:checked:hover {"
            "    background-color: #5a9fd4;"
            "}"
        );
        
        m_italicButton->setStyleSheet(
            "QToolButton {"
            "    background-color: #2d2d2d;"
            "    border: 1px solid #404040;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 32px;"
            "    min-height: 32px;"
            "    font-size: 16px;"
            "    font-style: italic;"
            "    color: #e0e0e0;"
            "}"
            "QToolButton:hover {"
            "    background-color: #353535;"
            "    border: 1px solid #505050;"
            "}"
            "QToolButton:checked {"
            "    background-color: #64b5f6;"
            "    border: 1px solid #64b5f6;"
            "    color: #ffffff;"
            "}"
            "QToolButton:checked:hover {"
            "    background-color: #5a9fd4;"
            "}"
        );
        
        m_underlineButton->setStyleSheet(
            "QToolButton {"
            "    background-color: #2d2d2d;"
            "    border: 1px solid #404040;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 32px;"
            "    min-height: 32px;"
            "    font-size: 16px;"
            "    text-decoration: underline;"
            "    color: #e0e0e0;"
            "}"
            "QToolButton:hover {"
            "    background-color: #353535;"
            "    border: 1px solid #505050;"
            "}"
            "QToolButton:checked {"
            "    background-color: #64b5f6;"
            "    border: 1px solid #64b5f6;"
            "    color: #ffffff;"
            "}"
            "QToolButton:checked:hover {"
            "    background-color: #5a9fd4;"
            "}"
        );
        
        m_fontSizeCombo->setStyleSheet(
            "QComboBox {"
            "    background-color: #2d2d2d;"
            "    border: 1px solid #404040;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 100px;"
            "    font-size: 14px;"
            "    color: #e0e0e0;"
            "}"
            "QComboBox:hover {"
            "    background-color: #353535;"
            "    border: 1px solid #505050;"
            "}"
            "QComboBox::drop-down {"
            "    border: none;"
            "    width: 20px;"
            "}"
            "QComboBox::down-arrow {"
            "    image: none;"
            "    border-left: 4px solid transparent;"
            "    border-right: 4px solid transparent;"
            "    border-top: 5px solid #e0e0e0;"
            "    margin-right: 8px;"
            "}"
            "QComboBox QAbstractItemView {"
            "    background-color: #2d2d2d;"
            "    border: 1px solid #404040;"
            "    border-radius: 6px;"
            "    selection-background-color: #64b5f6;"
            "    selection-color: #ffffff;"
            "    color: #e0e0e0;"
            "    padding: 4px;"
            "}"
        );
        
        m_contentEdit->setStyleSheet(
            "QTextEdit {"
            "    padding: 20px;"
            "    font-size: 15px;"
            "    line-height: 1.6;"
            "    border: 2px solid #404040;"
            "    border-radius: 12px;"
            "    background-color: #252525;"
            "    color: #e0e0e0;"
            "    selection-background-color: #64b5f6;"
            "    selection-color: #ffffff;"
            "}"
            "QTextEdit:focus {"
            "    border: 2px solid #64b5f6;"
            "    background-color: #2d2d2d;"
            "}"
            "QTextEdit:hover {"
            "    border: 2px solid #505050;"
            "}"
        );
        
        m_saveButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #66bb6a;"
            "    color: white;"
            "    padding: 14px 32px;"
            "    border: none;"
            "    border-radius: 10px;"
            "    font-size: 15px;"
            "    font-weight: 600;"
            "    min-width: 120px;"
            "    min-height: 24px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #5cb660;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #4caf50;"
            "}"
        );
    } else {
        // Светлая тема
        setStyleSheet(
            "QMainWindow {"
            "    background-color: #f5f5f7;"
            "}"
            "QMenuBar {"
            "    background-color: #ffffff;"
            "    border-bottom: 1px solid #e0e0e0;"
            "    padding: 4px;"
            "    font-size: 13px;"
            "}"
            "QMenuBar::item {"
            "    padding: 6px 12px;"
            "    border-radius: 4px;"
            "}"
            "QMenuBar::item:selected {"
            "    background-color: #f0f0f0;"
            "}"
            "QMenu {"
            "    background-color: #ffffff;"
            "    border: 1px solid #e0e0e0;"
            "    border-radius: 8px;"
            "    padding: 4px;"
            "}"
            "QMenu::item {"
            "    padding: 8px 24px;"
            "    border-radius: 4px;"
            "}"
            "QMenu::item:selected {"
            "    background-color: #e3f2fd;"
            "    color: #1976d2;"
            "}"
            "QStatusBar {"
            "    background-color: #ffffff;"
            "    border-top: 1px solid #e0e0e0;"
            "    color: #666666;"
            "    font-size: 12px;"
            "}"
        );
        
        m_centralWidget->setStyleSheet("background-color: #f5f5f7;");
        
        m_splitter->setStyleSheet(
            "QSplitter::handle {"
            "    background-color: #e0e0e0;"
            "    width: 1px;"
            "}"
            "QSplitter::handle:hover {"
            "    background-color: #bdbdbd;"
            "}"
        );
        
        m_leftPanel->setStyleSheet(
            "QWidget {"
            "    background-color: #ffffff;"
            "    border-right: 1px solid #e0e0e0;"
            "}"
        );
        
        // Заголовок панели
        if (m_sidebarTitle) {
            m_sidebarTitle->setStyleSheet(
                "QLabel {"
                "    font-size: 24px;"
                "    font-weight: bold;"
                "    color: #1a1a1a;"
                "    padding: 8px 0px;"
                "    background: transparent;"
                "}"
            );
        }
        
        m_searchEdit->setStyleSheet(
            "QLineEdit {"
            "    padding: 12px 16px;"
            "    font-size: 14px;"
            "    border: 2px solid #e0e0e0;"
            "    border-radius: 12px;"
            "    background-color: #f8f9fa;"
            "    color: #1a1a1a;"
            "}"
            "QLineEdit:focus {"
            "    border: 2px solid #1976d2;"
            "    background-color: #ffffff;"
            "}"
            "QLineEdit:hover {"
            "    border: 2px solid #bdbdbd;"
            "}"
        );
        
        m_notesList->setStyleSheet(
            "QListWidget {"
            "    background-color: transparent;"
            "    border: none;"
            "    outline: none;"
            "    font-size: 14px;"
            "}"
            "QListWidget::item {"
            "    background-color: #f8f9fa;"
            "    border: none;"
            "    border-radius: 8px;"
            "    padding: 12px 16px;"
            "    margin: 4px 0px;"
            "    color: #1a1a1a;"
            "    min-height: 24px;"
            "}"
            "QListWidget::item:hover {"
            "    background-color: #e3f2fd;"
            "    color: #1976d2;"
            "}"
            "QListWidget::item:selected {"
            "    background-color: #1976d2;"
            "    color: #ffffff;"
            "    font-weight: 500;"
            "}"
            "QListWidget::item:selected:hover {"
            "    background-color: #1565c0;"
            "}"
        );
        
        m_newNoteButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #1976d2;"
            "    color: white;"
            "    padding: 12px 20px;"
            "    border: none;"
            "    border-radius: 10px;"
            "    font-size: 14px;"
            "    font-weight: 500;"
            "    min-height: 20px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #1565c0;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #0d47a1;"
            "}"
        );
        
        m_deleteNoteButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #f44336;"
            "    color: white;"
            "    padding: 12px 20px;"
            "    border: none;"
            "    border-radius: 10px;"
            "    font-size: 14px;"
            "    font-weight: 500;"
            "    min-height: 20px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #d32f2f;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #b71c1c;"
            "}"
            "QPushButton:disabled {"
            "    background-color: #e0e0e0;"
            "    color: #9e9e9e;"
            "}"
        );
        
        m_rightPanel->setStyleSheet("QWidget { background-color: #ffffff; }");
        
        m_titleLabel->setStyleSheet(
            "QLabel {"
            "    font-size: 12px;"
            "    font-weight: 600;"
            "    color: #666666;"
            "    text-transform: uppercase;"
            "    letter-spacing: 0.5px;"
            "    padding: 0px 4px;"
            "}"
        );
        
        m_titleEdit->setStyleSheet(
            "QLineEdit {"
            "    padding: 16px 20px;"
            "    font-size: 24px;"
            "    font-weight: 600;"
            "    border: 2px solid #e0e0e0;"
            "    border-radius: 12px;"
            "    background-color: #fafafa;"
            "    color: #1a1a1a;"
            "}"
            "QLineEdit:focus {"
            "    border: 2px solid #1976d2;"
            "    background-color: #ffffff;"
            "}"
            "QLineEdit:hover {"
            "    border: 2px solid #bdbdbd;"
            "}"
        );
        
        m_contentLabel->setStyleSheet(
            "QLabel {"
            "    font-size: 12px;"
            "    font-weight: 600;"
            "    color: #666666;"
            "    text-transform: uppercase;"
            "    letter-spacing: 0.5px;"
            "    padding: 0px 4px;"
            "}"
        );
        
        m_formatToolbar->setStyleSheet(
            "QWidget {"
            "    background-color: #fafafa;"
            "    border: 2px solid #e0e0e0;"
            "    border-radius: 12px;"
            "    padding: 8px 12px;"
            "}"
        );
        
        m_boldButton->setStyleSheet(
            "QToolButton {"
            "    background-color: #ffffff;"
            "    border: 1px solid #e0e0e0;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 32px;"
            "    min-height: 32px;"
            "    font-size: 16px;"
            "    font-weight: bold;"
            "    color: #1a1a1a;"
            "}"
            "QToolButton:hover {"
            "    background-color: #f5f5f5;"
            "    border: 1px solid #bdbdbd;"
            "}"
            "QToolButton:checked {"
            "    background-color: #1976d2;"
            "    border: 1px solid #1976d2;"
            "    color: #ffffff;"
            "}"
            "QToolButton:checked:hover {"
            "    background-color: #1565c0;"
            "}"
        );
        
        m_italicButton->setStyleSheet(
            "QToolButton {"
            "    background-color: #ffffff;"
            "    border: 1px solid #e0e0e0;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 32px;"
            "    min-height: 32px;"
            "    font-size: 16px;"
            "    font-style: italic;"
            "    color: #1a1a1a;"
            "}"
            "QToolButton:hover {"
            "    background-color: #f5f5f5;"
            "    border: 1px solid #bdbdbd;"
            "}"
            "QToolButton:checked {"
            "    background-color: #1976d2;"
            "    border: 1px solid #1976d2;"
            "    color: #ffffff;"
            "}"
            "QToolButton:checked:hover {"
            "    background-color: #1565c0;"
            "}"
        );
        
        m_underlineButton->setStyleSheet(
            "QToolButton {"
            "    background-color: #ffffff;"
            "    border: 1px solid #e0e0e0;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 32px;"
            "    min-height: 32px;"
            "    font-size: 16px;"
            "    text-decoration: underline;"
            "    color: #1a1a1a;"
            "}"
            "QToolButton:hover {"
            "    background-color: #f5f5f5;"
            "    border: 1px solid #bdbdbd;"
            "}"
            "QToolButton:checked {"
            "    background-color: #1976d2;"
            "    border: 1px solid #1976d2;"
            "    color: #ffffff;"
            "}"
            "QToolButton:checked:hover {"
            "    background-color: #1565c0;"
            "}"
        );
        
        m_fontSizeCombo->setStyleSheet(
            "QComboBox {"
            "    background-color: #ffffff;"
            "    border: 1px solid #e0e0e0;"
            "    border-radius: 6px;"
            "    padding: 8px 12px;"
            "    min-width: 80px;"
            "    font-size: 14px;"
            "    color: #1a1a1a;"
            "}"
            "QComboBox:hover {"
            "    background-color: #f5f5f5;"
            "    border: 1px solid #bdbdbd;"
            "}"
            "QComboBox::drop-down {"
            "    border: none;"
            "    width: 20px;"
            "}"
            "QComboBox::down-arrow {"
            "    image: none;"
            "    border-left: 4px solid transparent;"
            "    border-right: 4px solid transparent;"
            "    border-top: 5px solid #1a1a1a;"
            "    margin-right: 8px;"
            "}"
            "QComboBox QAbstractItemView {"
            "    background-color: #ffffff;"
            "    border: 1px solid #e0e0e0;"
            "    border-radius: 6px;"
            "    selection-background-color: #e3f2fd;"
            "    selection-color: #1976d2;"
            "    color: #1a1a1a;"
            "    padding: 4px;"
            "}"
            "QComboBox QLineEdit {"
            "    background-color: transparent;"
            "    border: none;"
            "    color: #1a1a1a;"
            "    padding: 0px;"
            "}"
        );
        
        m_contentEdit->setStyleSheet(
            "QTextEdit {"
            "    padding: 20px;"
            "    font-size: 15px;"
            "    line-height: 1.6;"
            "    border: 2px solid #e0e0e0;"
            "    border-radius: 12px;"
            "    background-color: #fafafa;"
            "    color: #1a1a1a;"
            "    selection-background-color: #e3f2fd;"
            "    selection-color: #1976d2;"
            "}"
            "QTextEdit:focus {"
            "    border: 2px solid #1976d2;"
            "    background-color: #ffffff;"
            "}"
            "QTextEdit:hover {"
            "    border: 2px solid #bdbdbd;"
            "}"
        );
        
        m_saveButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #4caf50;"
            "    color: white;"
            "    padding: 14px 32px;"
            "    border: none;"
            "    border-radius: 10px;"
            "    font-size: 15px;"
            "    font-weight: 600;"
            "    min-width: 120px;"
            "    min-height: 24px;"
            "}"
            "QPushButton:hover {"
            "    background-color: #43a047;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #388e3c;"
            "}"
        );
    }
}

void MainWindow::onSystemThemeChanged() {
    bool newTheme = isSystemThemeDark();
    if (newTheme != m_isDarkTheme) {
        applyTheme(newTheme);
    }
}

void MainWindow::setupMenuBar() {
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    
    QAction* newAction = new QAction("Новая заметка", this);
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::onNewNote);
    fileMenu->addAction(newAction);
    
    QAction* saveAction = new QAction("Сохранить", this);
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::onSaveNote);
    fileMenu->addAction(saveAction);
    
    fileMenu->addSeparator();
    
    QAction* exitAction = new QAction("Выход", this);
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    fileMenu->addAction(exitAction);
    
    QMenu* helpMenu = menuBar()->addMenu("Справка");
    QAction* aboutAction = new QAction("О программе", this);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
    helpMenu->addAction(aboutAction);
}

void MainWindow::setupStatusBar() {
    statusBar()->showMessage("Готово");
}

void MainWindow::loadNotes() {
    updateNoteList();
    statusBar()->showMessage(QString("Загружено заметок: %1").arg(m_notesManager->getNoteCount()));
}

void MainWindow::updateNoteList() {
    m_isLoading = true;
    m_notesList->clear();
    
    QString searchText = m_searchEdit->text();
    QList<Note> notes;
    
    if (searchText.isEmpty()) {
        notes = m_notesManager->getAllNotes();
    } else {
        notes = m_notesManager->searchNotes(searchText);
    }
    
    for (const auto& note : notes) {
        QString title = note.getTitle().isEmpty() ? "(Без названия)" : note.getTitle();
        QString content = note.getContent();
        
        // Удаляем HTML-теги для превью
        QString plainContent = content;
        
        // Сначала удаляем содержимое тегов <style> и <script> (включая сами теги)
        plainContent.remove(QRegularExpression("<style[^>]*>.*?</style>", QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption));
        plainContent.remove(QRegularExpression("<script[^>]*>.*?</script>", QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption));
        
        // Затем удаляем все остальные HTML-теги
        plainContent.remove(QRegularExpression("<[^>]*>"));
        
        // Заменяем HTML-сущности
        plainContent = plainContent.replace("&nbsp;", " ");
        plainContent = plainContent.replace("&lt;", "<");
        plainContent = plainContent.replace("&gt;", ">");
        plainContent = plainContent.replace("&amp;", "&");
        
        // Обрезаем содержимое для превью
        if (plainContent.length() > 60) {
            plainContent = plainContent.left(60) + "...";
        }
        plainContent = plainContent.replace('\n', ' ').trimmed();
        
        QString displayText = title;
        if (!plainContent.isEmpty()) {
            displayText += "\n" + plainContent;
        }
        
        QListWidgetItem* item = new QListWidgetItem(displayText, m_notesList);
        item->setData(Qt::UserRole, note.getId());
        
        // Устанавливаем высоту элемента для многострочного текста
        if (!plainContent.isEmpty()) {
            item->setSizeHint(QSize(item->sizeHint().width(), 60));
        } else {
            item->setSizeHint(QSize(item->sizeHint().width(), 48));
        }
    }
    
    m_isLoading = false;
}

void MainWindow::onNoteSelected() {
    if (m_isLoading) return;
    
    saveCurrentNote();
    
    int id = getSelectedNoteId();
    if (id == -1) {
        clearEditor();
        return;
    }
    
    Note note = m_notesManager->getNote(id);
    if (note.getId() != -1) {
        m_currentNoteId = id;
        m_titleEdit->setText(note.getTitle());
        
        // Загружаем HTML-контент с форматированием
        QString content = note.getContent();
        if (content.isEmpty()) {
            m_contentEdit->clear();
        } else {
            // Пытаемся загрузить как HTML, если не получается - как plain text
            m_contentEdit->setHtml(content);
        }
        
        // Перемещаем курсор в начало и обновляем состояние кнопок
        QTextCursor cursor = m_contentEdit->textCursor();
        cursor.movePosition(QTextCursor::Start);
        m_contentEdit->setTextCursor(cursor);
        
        // Обновляем состояние кнопок форматирования на основе форматирования в начале документа
        QTextCharFormat format = cursor.charFormat();
        m_boldButton->setChecked(format.fontWeight() == QFont::Bold);
        m_italicButton->setChecked(format.fontItalic());
        m_underlineButton->setChecked(format.fontUnderline());
        
        // Обновляем размер шрифта
        QFont font = format.font();
        int fontSize = font.pixelSize();
        if (fontSize <= 0) {
            qreal pointSize = font.pointSizeF();
            if (pointSize > 0) {
                fontSize = static_cast<int>(pointSize * 1.33);
            } else {
                fontSize = 15; // Значение по умолчанию
            }
        }
        
        // Обновляем текст в комбобоксе с текущим размером шрифта
        // Если размер совпадает с одним из предустановленных, выбираем его
        int closestIndex = -1;
        int minDiff = 999;
        for (int i = 0; i < m_fontSizeCombo->count(); ++i) {
            int itemSize = m_fontSizeCombo->itemData(i).toInt();
            int diff = qAbs(fontSize - itemSize);
            if (diff < minDiff) {
                minDiff = diff;
                closestIndex = i;
            }
        }
        
        // Если размер точно совпадает с одним из предустановленных, выбираем его
        if (minDiff == 0 && closestIndex >= 0) {
            m_fontSizeCombo->setCurrentIndex(closestIndex);
        } else {
            // Иначе устанавливаем текст напрямую
            m_fontSizeCombo->setEditText(QString::number(fontSize));
        }
        
        statusBar()->showMessage(QString("Заметка: %1").arg(note.getTitle()));
    }
}

void MainWindow::onNewNote() {
    saveCurrentNote();
    clearEditor();
    m_currentNoteId = -1;
    m_notesList->clearSelection();
    m_titleEdit->setFocus();
    statusBar()->showMessage("Создание новой заметки");
}

void MainWindow::onSaveNote() {
    QString title = m_titleEdit->text().trimmed();
    QString content = m_contentEdit->toHtml();
    
    // Проверяем, не пуста ли заметка (учитываем HTML-теги)
    QString plainContent = m_contentEdit->toPlainText().trimmed();
    if (title.isEmpty() && plainContent.isEmpty()) {
        QMessageBox::warning(this, "Предупреждение", "Заметка не может быть пустой!");
        return;
    }
    
    Note note(title, content);
    
    if (m_currentNoteId == -1) {
        // Новая заметка
        int newId = m_notesManager->addNote(note);
        m_currentNoteId = newId;
        updateNoteList();
        selectNote(newId);
    } else {
        // Обновление существующей
        m_notesManager->updateNote(m_currentNoteId, note);
        updateNoteList();
        selectNote(m_currentNoteId);
    }
    
    // Сохраняем все заметки в файл
    m_notesManager->saveToFile();
    
    statusBar()->showMessage("Заметка сохранена");
}

void MainWindow::onDeleteNote() {
    int id = getSelectedNoteId();
    if (id == -1) {
        QMessageBox::information(this, "Информация", "Выберите заметку для удаления");
        return;
    }
    
    int ret = QMessageBox::question(this, "Подтверждение", 
                                     "Вы уверены, что хотите удалить эту заметку?",
                                     QMessageBox::Yes | QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        m_notesManager->deleteNote(id);
        updateNoteList();
        clearEditor();
        m_currentNoteId = -1;
        
        // Сохраняем все заметки в файл после удаления
        if (!m_notesManager->saveToFile()) {
            QMessageBox::warning(this, "Ошибка", "Не удалось сохранить изменения в файл!");
        } else {
            statusBar()->showMessage("Заметка удалена");
        }
    }
}

void MainWindow::onSearchChanged(const QString& text) {
    Q_UNUSED(text);
    updateNoteList();
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "О программе",
        "Заметки v1.0\n\n"
        "Кроссплатформенное приложение для управления заметками.\n"
        "Разработано на C++17 с использованием Qt.");
}

void MainWindow::saveCurrentNote() {
    if (m_currentNoteId == -1) {
        // Проверяем, есть ли несохраненные изменения
        QString title = m_titleEdit->text().trimmed();
        QString plainContent = m_contentEdit->toPlainText().trimmed();
        
        if (!title.isEmpty() || !plainContent.isEmpty()) {
            // Автоматически сохраняем новую заметку
            QString htmlContent = m_contentEdit->toHtml();
            Note note(title, htmlContent);
            int newId = m_notesManager->addNote(note);
            m_currentNoteId = newId;
            updateNoteList();
            // Сохраняем все заметки в файл (без показа ошибок для автоматического сохранения)
            m_notesManager->saveToFile();
        }
    } else {
        // Сохраняем изменения в текущей заметке
        QString title = m_titleEdit->text().trimmed();
        QString htmlContent = m_contentEdit->toHtml();
        Note note(title, htmlContent);
        m_notesManager->updateNote(m_currentNoteId, note);
        // Сохраняем все заметки в файл (без показа ошибок для автоматического сохранения)
        m_notesManager->saveToFile();
    }
}

void MainWindow::clearEditor() {
    m_titleEdit->clear();
    m_contentEdit->clear();
    m_currentNoteId = -1;
    
    // Сбрасываем форматирование курсора к значениям по умолчанию
    QTextCursor cursor = m_contentEdit->textCursor();
    QTextCharFormat defaultFormat;
    defaultFormat.setFontWeight(QFont::Normal);
    defaultFormat.setFontItalic(false);
    defaultFormat.setFontUnderline(false);
    QFont defaultFont = defaultFormat.font();
    defaultFont.setPixelSize(15); // Normal размер по умолчанию
    defaultFormat.setFont(defaultFont);
    cursor.setCharFormat(defaultFormat);
    m_contentEdit->setTextCursor(cursor);
    m_contentEdit->setCurrentCharFormat(defaultFormat);
    
    // Сбрасываем состояние кнопок форматирования
    m_boldButton->setChecked(false);
    m_italicButton->setChecked(false);
    m_underlineButton->setChecked(false);
    m_fontSizeCombo->setCurrentIndex(1); // Normal
}

void MainWindow::selectNote(int id) {
    for (int i = 0; i < m_notesList->count(); ++i) {
        QListWidgetItem* item = m_notesList->item(i);
        if (item->data(Qt::UserRole).toInt() == id) {
            m_notesList->setCurrentItem(item);
            break;
        }
    }
}

int MainWindow::getSelectedNoteId() const {
    QListWidgetItem* currentItem = m_notesList->currentItem();
    if (currentItem) {
        return currentItem->data(Qt::UserRole).toInt();
    }
    return -1;
}

void MainWindow::onBoldClicked() {
    QTextCharFormat format;
    format.setFontWeight(m_boldButton->isChecked() ? QFont::Bold : QFont::Normal);
    
    QTextCursor cursor = m_contentEdit->textCursor();
    if (cursor.hasSelection()) {
        // Применяем форматирование только к выделенному тексту
        cursor.mergeCharFormat(format);
        m_contentEdit->setTextCursor(cursor);
    } else {
        // Устанавливаем форматирование только для будущего ввода
        QTextCharFormat currentFormat = m_contentEdit->currentCharFormat();
        currentFormat.setFontWeight(m_boldButton->isChecked() ? QFont::Bold : QFont::Normal);
        m_contentEdit->setCurrentCharFormat(currentFormat);
    }
}

void MainWindow::onItalicClicked() {
    QTextCharFormat format;
    format.setFontItalic(m_italicButton->isChecked());
    
    QTextCursor cursor = m_contentEdit->textCursor();
    if (cursor.hasSelection()) {
        // Применяем форматирование только к выделенному тексту
        cursor.mergeCharFormat(format);
        m_contentEdit->setTextCursor(cursor);
    } else {
        // Устанавливаем форматирование только для будущего ввода
        QTextCharFormat currentFormat = m_contentEdit->currentCharFormat();
        currentFormat.setFontItalic(m_italicButton->isChecked());
        m_contentEdit->setCurrentCharFormat(currentFormat);
    }
}

void MainWindow::onUnderlineClicked() {
    QTextCharFormat format;
    format.setFontUnderline(m_underlineButton->isChecked());
    
    QTextCursor cursor = m_contentEdit->textCursor();
    if (cursor.hasSelection()) {
        // Применяем форматирование только к выделенному тексту
        cursor.mergeCharFormat(format);
        m_contentEdit->setTextCursor(cursor);
    } else {
        // Устанавливаем форматирование только для будущего ввода
        QTextCharFormat currentFormat = m_contentEdit->currentCharFormat();
        currentFormat.setFontUnderline(m_underlineButton->isChecked());
        m_contentEdit->setCurrentCharFormat(currentFormat);
    }
}

void MainWindow::onFontSizeChanged(const QString& size) {
    // Пытаемся получить размер из данных элемента, если не получается - из текста
    int fontSize = m_fontSizeCombo->currentData().toInt();
    if (fontSize <= 0) {
        // Если данные не установлены (например, пользователь ввел свой размер), парсим текст
        bool ok;
        fontSize = size.toInt(&ok);
        if (!ok || fontSize <= 0) {
            fontSize = 15; // Значение по умолчанию
        }
    }
    
    // Ограничиваем размер шрифта разумными пределами
    if (fontSize < 8) fontSize = 8;
    if (fontSize > 200) fontSize = 200;
    
    QTextCharFormat format;
    QFont font = format.font();
    font.setPixelSize(fontSize);
    format.setFont(font);
    
    QTextCursor cursor = m_contentEdit->textCursor();
    if (cursor.hasSelection()) {
        // Применяем форматирование только к выделенному тексту
        cursor.mergeCharFormat(format);
        m_contentEdit->setTextCursor(cursor);
    } else {
        // Устанавливаем форматирование только для будущего ввода
        QTextCharFormat currentFormat = m_contentEdit->currentCharFormat();
        QFont currentFont = currentFormat.font();
        currentFont.setPixelSize(fontSize);
        currentFormat.setFont(currentFont);
        m_contentEdit->setCurrentCharFormat(currentFormat);
    }
}
