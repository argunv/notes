#include "Note.h"

Note::Note() 
    : m_id(-1), m_title(""), m_content(""), 
      m_createdDate(QDateTime::currentDateTime()),
      m_modifiedDate(QDateTime::currentDateTime())
{
}

Note::Note(const QString& title, const QString& content)
    : m_id(-1), m_title(title), m_content(content),
      m_createdDate(QDateTime::currentDateTime()),
      m_modifiedDate(QDateTime::currentDateTime())
{
}

QString Note::getTitle() const {
    return m_title;
}

void Note::setTitle(const QString& title) {
    m_title = title;
    updateModifiedDate();
}

QString Note::getContent() const {
    return m_content;
}

void Note::setContent(const QString& content) {
    m_content = content;
    updateModifiedDate();
}

QDateTime Note::getCreatedDate() const {
    return m_createdDate;
}

QDateTime Note::getModifiedDate() const {
    return m_modifiedDate;
}

void Note::updateModifiedDate() {
    m_modifiedDate = QDateTime::currentDateTime();
}

int Note::getId() const {
    return m_id;
}

void Note::setId(int id) {
    m_id = id;
}

bool Note::isEmpty() const {
    return m_title.isEmpty() && m_content.isEmpty();
}
