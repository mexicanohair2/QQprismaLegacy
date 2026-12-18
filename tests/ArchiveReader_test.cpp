// SPDX-License-Identifier: GPL-3.0-only
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "archive/ArchiveReader.h"

namespace {
void writeOctal(QByteArray& header, qsizetype offset, qsizetype width, quint64 value)
{
    const auto digits = QByteArray::number(value, 8).rightJustified(width - 1, '0');
    header.replace(offset, width, digits + '\0');
}
QByteArray tarHeader(const QByteArray& name, quint64 size)
{
    QByteArray header(512, '\0');
    header.replace(0, name.size(), name);
    writeOctal(header, 100, 8, 0644);
    writeOctal(header, 108, 8, 0);
    writeOctal(header, 116, 8, 0);
    writeOctal(header, 124, 12, size);
    writeOctal(header, 136, 12, 0);
    header.replace(148, 8, QByteArray(8, ' '));
    header[156] = '0';
    header.replace(257, 6, QByteArray("ustar\0", 6));
    header.replace(263, 2, QByteArray("00", 2));
    quint64 checksum = 0;
    for (const auto byte : header) checksum += static_cast<unsigned char>(byte);
    const auto field = QByteArray::number(checksum, 8).rightJustified(6, '0') + '\0' + ' ';
    header.replace(148, 8, field);
    return header;
}
QByteArray validTar()
{
    QByteArray archive = tarHeader("entry.txt", 1);
    archive += "x";
    archive += QByteArray(511, '\0');
    archive += QByteArray(1024, '\0');
    return archive;
}
bool writeFixture(const QString& path, const QByteArray& bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    if (file.write(bytes) != bytes.size()) return false;
    file.close();
    return true;
}
} // namespace

class ArchiveReaderTest : public QObject {
    Q_OBJECT
private slots:
    void cleanEndOfArchiveSucceeds()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("valid.tar");
        QVERIFY(writeFixture(path, validTar()));
        MMCZip::ArchiveReader reader(path);
        int entries = 0;
        const auto result = reader.parse([&](MMCZip::ArchiveReader::File* file) -> Result<bool> {
            ++entries;
            if (auto skipped = file->skip(); !skipped) return std::unexpected{ skipped.error() };
            return false;
        });
        QVERIFY(result);
        QCOMPARE(entries, 1);
    }
    void callbackRequestedStopSucceeds()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("early-stop.tar");
        QVERIFY(writeFixture(path, validTar()));
        MMCZip::ArchiveReader reader(path);
        const auto result = reader.parse([](MMCZip::ArchiveReader::File*) -> Result<bool> { return true; });
        QVERIFY(result);
    }
    void truncatedNextHeaderFails()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("truncated-header.tar");
        auto bytes = validTar();
        bytes.chop(1024);
        bytes += QByteArray(100, 'X');
        QVERIFY(writeFixture(path, bytes));
        MMCZip::ArchiveReader reader(path);
        const auto result = reader.parse([](MMCZip::ArchiveReader::File* file) -> Result<bool> {
            if (auto skipped = file->skip(); !skipped) return std::unexpected{ skipped.error() };
            return false;
        });
        QVERIFY(!result);
    }
    void truncatedEntryDataFails()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("truncated-data.tar");
        auto bytes = tarHeader("entry.txt", 20);
        bytes += "short";
        QVERIFY(writeFixture(path, bytes));
        MMCZip::ArchiveReader reader(path);
        const auto result = reader.parse([](MMCZip::ArchiveReader::File* file) -> Result<bool> {
            if (auto skipped = file->skip(); !skipped) return std::unexpected{ skipped.error() };
            return false;
        });
        QVERIFY(!result);
    }

    void missingFileAtCleanEofReportsNotFound()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("valid-missing.tar");
        QVERIFY(writeFixture(path, validTar()));
        MMCZip::ArchiveReader reader(path);
        const auto result = reader.readFile("missing.txt");
        QVERIFY(!result);
        QCOMPARE(result.error(), QStringLiteral("File not found"));
    }

    void missingFileAfterTruncatedHeaderReportsArchiveError()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("truncated-search.tar");
        auto bytes = validTar();
        bytes.chop(1024);
        bytes += QByteArray(100, 'X');
        QVERIFY(writeFixture(path, bytes));
        MMCZip::ArchiveReader reader(path);
        const auto result = reader.readFile("missing.txt");
        QVERIFY(!result);
        QVERIFY(result.error().contains(QStringLiteral("Failed to read archive header")));
    }
};
QTEST_GUILESS_MAIN(ArchiveReaderTest)
#include "ArchiveReader_test.moc"
