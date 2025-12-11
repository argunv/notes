#ifndef NOTE_H
#define NOTE_H

#include <QString>
#include <QDateTime>

class Note {
public:
    Note();
    Note(const QString& title, const QString& content);
    
    QString getTitle() const;
    void setTitle(const QString& title);
    
    QString getContent() const;
    void setContent(const QString& content);
    
    QDateTime getCreatedDate() const;
    QDateTime getModifiedDate() const;
    void updateModifiedDate();
    
    int getId() const;
    void setId(int id);
    
    bool isEmpty() const;
    
private:
    int m_id;
    QString m_title;
    QString m_content;
    QDateTime m_createdDate;
    QDateTime m_modifiedDate;
};

#endif // NOTE_H
