#include "NotesManager.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QRegularExpression>

NotesManager::NotesManager() : m_nextId(1) {
    // Определяем путь к файлу данных в домашней директории пользователя
    QString homePath = QDir::homePath();
    m_dataFile = QDir(homePath).filePath(".notes_data.json");
    
    // Пытаемся загрузить существующие заметки
    loadFromFile();
}

NotesManager::~NotesManager() {
    // Автоматически сохраняем при выходе
    saveToFile();
}

int NotesManager::addNote(const Note& note) {
    Note newNote = note;
    int id = generateId();
    newNote.setId(id);
    m_notes.append(newNote);
    return id;
}

void NotesManager::updateNote(int id, const Note& note) {
    for (auto& n : m_notes) {
        if (n.getId() == id) {
            n.setTitle(note.getTitle());
            n.setContent(note.getContent());
            n.updateModifiedDate();
            return;
        }
    }
}

void NotesManager::deleteNote(int id) {
    for (int i = 0; i < m_notes.size(); ++i) {
        if (m_notes[i].getId() == id) {
            m_notes.removeAt(i);
            break;
        }
    }
}

Note NotesManager::getNote(int id) const {
    for (const auto& note : m_notes) {
        if (note.getId() == id) {
            return note;
        }
    }
    return Note();
}

QList<Note> NotesManager::getAllNotes() const {
    return m_notes;
}

int NotesManager::getNoteCount() const {
    return m_notes.size();
}

bool NotesManager::saveToFile(const QString& filename) {
    QJsonArray notesArray;
    
    for (const auto& note : m_notes) {
        notesArray.append(noteToJson(note));
    }
    
    QJsonDocument doc(notesArray);
    
    QString filePath = filename;
    if (filename == "notes_data.json") {
        filePath = m_dataFile;
    }
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    
    QByteArray jsonData = doc.toJson(QJsonDocument::Indented);
    qint64 bytesWritten = file.write(jsonData);
    file.close();
    
    return bytesWritten == jsonData.size();
}

bool NotesManager::loadFromFile(const QString& filename) {
    QString filePath = filename;
    if (filename == "notes_data.json") {
        filePath = m_dataFile;
    }
    
    QFile file(filePath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        return false;
    }
    
    m_notes.clear();
    QJsonArray notesArray = doc.array();
    
    for (const auto& value : notesArray) {
        if (value.isObject()) {
            Note note = noteFromJson(value.toObject());
            // Добавляем заметку, если у неё есть ID (значит она валидна)
            if (note.getId() >= 0) {
                m_notes.append(note);
                if (note.getId() >= m_nextId) {
                    m_nextId = note.getId() + 1;
                }
            }
        }
    }
    
    return true;
}

QList<Note> NotesManager::searchNotes(const QString& query) const {
    QList<Note> results;
    QString lowerQuery = query.toLower();
    
    for (const auto& note : m_notes) {
        // Ищем в заголовке
        if (note.getTitle().toLower().contains(lowerQuery)) {
            results.append(note);
            continue;
        }
        
        // Ищем в содержимом (HTML-контент)
        QString content = note.getContent();
        // Удаляем HTML-теги для поиска по plain text
        QString plainContent = content;
        
        // Сначала удаляем содержимое тегов <style> и <script> (включая сами теги)
        plainContent.remove(QRegularExpression("<style[^>]*>.*?</style>", QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption));
        plainContent.remove(QRegularExpression("<script[^>]*>.*?</script>", QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption));
        
        // Затем удаляем все остальные HTML-теги
        plainContent.remove(QRegularExpression("<[^>]*>"));
        
        if (plainContent.toLower().contains(lowerQuery)) {
            results.append(note);
        }
    }
    
    return results;
}

void NotesManager::clear() {
    m_notes.clear();
    m_nextId = 1;
}

int NotesManager::generateId() {
    return m_nextId++;
}

Note NotesManager::noteFromJson(const QJsonObject& json) const {
    // Проверяем обязательные поля
    if (!json.contains("id") || !json["id"].isDouble()) {
        return Note(); // Возвращаем пустую заметку с id = -1
    }
    
    QString title = json.contains("title") && json["title"].isString() 
                    ? json["title"].toString() 
                    : QString();
    QString content = json.contains("content") && json["content"].isString() 
                      ? json["content"].toString() 
                      : QString();
    
    Note note(title, content);
    note.setId(json["id"].toInt());
    
    // Примечание: даты createdDate и modifiedDate сохраняются в JSON,
    // но при загрузке создается новая заметка с текущими датами.
    // Это нормально, так как Note не предоставляет методы для установки дат.
    // Если нужно сохранять оригинальные даты, следует добавить setCreatedDate/setModifiedDate в Note.
    
    return note;
}

QJsonObject NotesManager::noteToJson(const Note& note) const {
    QJsonObject json;
    json["id"] = note.getId();
    json["title"] = note.getTitle();
    json["content"] = note.getContent();
    json["createdDate"] = note.getCreatedDate().toString(Qt::ISODate);
    json["modifiedDate"] = note.getModifiedDate().toString(Qt::ISODate);
    return json;
}
