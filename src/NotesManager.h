#ifndef NOTESMANAGER_H
#define NOTESMANAGER_H

#include <QString>
#include <QList>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include "Note.h"

class NotesManager {
public:
    NotesManager();
    ~NotesManager();
    
    // Управление заметками
    int addNote(const Note& note);
    void updateNote(int id, const Note& note);
    void deleteNote(int id);
    Note getNote(int id) const;
    QList<Note> getAllNotes() const;
    int getNoteCount() const;
    
    // Сохранение и загрузка
    bool saveToFile(const QString& filename = "notes_data.json");
    bool loadFromFile(const QString& filename = "notes_data.json");
    
    // Поиск
    QList<Note> searchNotes(const QString& query) const;
    
    void clear();
    
private:
    QList<Note> m_notes;
    int m_nextId;
    QString m_dataFile;
    
    int generateId();
    Note noteFromJson(const QJsonObject& json) const;
    QJsonObject noteToJson(const Note& note) const;
};

#endif // NOTESMANAGER_H
