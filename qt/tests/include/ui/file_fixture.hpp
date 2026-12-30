#ifndef YODAU_APP_TESTS_FILE_FIXTURE_HPP
#define YODAU_APP_TESTS_FILE_FIXTURE_HPP

#include "widgets/file_transport.hpp"
#include "widgets/grid_view.hpp"
#include "widgets/stream_board.hpp"
#include "widgets/stream_cell.hpp"

#include <QComboBox>
#include <QTemporaryDir>

namespace file_tests {

/// Generate an eight-second local video for transport and lifecycle checks.
/// Return false if ffmpeg fails or exceeds the five-second setup timeout.
bool create_clip(const QString& path);

struct fixture {
    QTemporaryDir files;
    stream_board board;
    stream_cell* cell { nullptr };
    QMediaPlayer* player { nullptr };
    file_transport* controls { nullptr };

    fixture();
    void open() const;

    template <class T> T* control(const char* name) {
        return controls->findChild<T*>(QString::fromLatin1(name));
    }
};

/// Simulate user activation. A programmatic index change alone does not emit
/// activated.
void choose_rate(QComboBox* combo, double rate);

} // namespace file_tests

#endif // YODAU_APP_TESTS_FILE_FIXTURE_HPP
