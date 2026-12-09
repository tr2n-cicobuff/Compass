// AppData.cpp

#include "AppData.h"

namespace compass {

AppData::AppData(QObject *parent)
    : QObject(parent)
{
}

void AppData::replaceAll(Data data)
{
    // data is taken by value: the caller can hand it over with std::move,
    // and then the lists are moved into m_data instead of copied.
    m_data = std::move(data);
    emit changed(All);
}

} // namespace compass
