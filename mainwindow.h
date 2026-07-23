#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "packetbuffer.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;
class QTableWidget;
class QTableWidgetItem;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void buildUi();
    void connectSignals();
    void updateIndexRanges();
    void rebuildByteTable();
    void refreshByteCell(int byteIndex);
    void refreshOutput();
    void selectByte(int byteIndex);
    bool parseHexByte(const QString &text, quint8 *value) const;
    bool parseBitSelection(const QString &text, quint8 *mask, QString *description) const;
    void showStatus(const QString &message, bool isError = false);

    PacketBuffer m_packet;
    bool m_updatingTable = false;
    int m_bytesPerRow = 16;

    QSpinBox *m_lengthSpin = nullptr;
    QSpinBox *m_byteIndexSpin = nullptr;
    QLineEdit *m_byteValueEdit = nullptr;
    QSpinBox *m_bitByteIndexSpin = nullptr;
    QLineEdit *m_bitIndicesEdit = nullptr;
    QComboBox *m_bitValueCombo = nullptr;
    QSpinBox *m_bitFieldValueSpin = nullptr;
    QSpinBox *m_bytesPerRowSpin = nullptr;
    QTableWidget *m_byteTable = nullptr;
    QPlainTextEdit *m_outputEdit = nullptr;
    QLabel *m_outputInfoLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
};

#endif // MAINWINDOW_H
