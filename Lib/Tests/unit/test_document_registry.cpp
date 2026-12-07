#include <QtTest>
#include "../Core/DocumentRegistry.h"


class DocumentRegistryTest final : public QObject {
    Q_OBJECT

private slots:
    void initiallyEmpty();
    void insertsAndReadsDocument();
    void upsertUpdatesNameAndPath();
    void emptyPathPreservesExistingPath();
    void rejectsNegativeId();
    void removeExistingAndUnknownDocument();
    void clearRemovesAllDocuments();
    void replaceReplacesAndDeduplicates();
    void missingProjectReturnsDefaultValue();
    void supportsLargeDocumentIds();
};


void DocumentRegistryTest::initiallyEmpty() {
    UI::DocumentRegistry registry;
    QVERIFY(!registry.contains(1));
    QCOMPARE(registry.project(1).id, UI::DocumentId(-1));
}


void DocumentRegistryTest::insertsAndReadsDocument() {
    UI::DocumentRegistry registry;
    const UI::ProjectData input{42, QStringLiteral("/tmp/drawing.op"), QStringLiteral("Drawing")};
    registry.upsert(input);
    QVERIFY(registry.contains(42));
    const auto actual = registry.project(42);
    QCOMPARE(actual.id, UI::DocumentId(42));
    QCOMPARE(actual.fullPath, input.fullPath);
    QCOMPARE(actual.name, input.name);
}


void DocumentRegistryTest::upsertUpdatesNameAndPath() {
    UI::DocumentRegistry registry;
    registry.upsert({7, QStringLiteral("/old/file.op"), QStringLiteral("Old")});
    registry.upsert({7, QStringLiteral("/new/file.op"), QStringLiteral("New")});
    QCOMPARE(registry.project(7).fullPath, QStringLiteral("/new/file.op"));
    QCOMPARE(registry.project(7).name, QStringLiteral("New"));
}


void DocumentRegistryTest::emptyPathPreservesExistingPath() {
    UI::DocumentRegistry registry;
    registry.upsert({3, QStringLiteral("/persist/file.op"), QStringLiteral("First")});
    registry.upsert({3, QString(), QStringLiteral("Renamed")});
    const auto result = registry.project(3);
    QCOMPARE(result.fullPath, QStringLiteral("/persist/file.op"));
    QCOMPARE(result.name, QStringLiteral("Renamed"));
}


void DocumentRegistryTest::rejectsNegativeId() {
    UI::DocumentRegistry registry;
    registry.upsert({-1, QStringLiteral("/bad"), QStringLiteral("Bad")});
    registry.upsert({-99, QStringLiteral("/bad2"), QStringLiteral("Bad2")});
    QVERIFY(!registry.contains(-1));
    QVERIFY(!registry.contains(-99));
}


void DocumentRegistryTest::removeExistingAndUnknownDocument() {
    UI::DocumentRegistry registry;
    registry.upsert({1, {}, QStringLiteral("One")});
    registry.upsert({2, {}, QStringLiteral("Two")});
    registry.remove(1);
    QVERIFY(!registry.contains(1));
    QVERIFY(registry.contains(2));
    registry.remove(999); // Must be a harmless no-op.
    QCOMPARE(registry.project(2).name, QStringLiteral("Two"));
}


void DocumentRegistryTest::clearRemovesAllDocuments() {
    UI::DocumentRegistry registry;
    registry.upsert({1, {}, QStringLiteral("One")});
    registry.upsert({2, {}, QStringLiteral("Two")});
    registry.clear();
    QVERIFY(!registry.contains(1));
    QVERIFY(!registry.contains(2));
}


void DocumentRegistryTest::replaceReplacesAndDeduplicates() {
    UI::DocumentRegistry registry;
    registry.upsert({1, {}, QStringLiteral("Old")});
    registry.replace({
        {2, QStringLiteral("/a"), QStringLiteral("First")},
        {2, QStringLiteral("/b"), QStringLiteral("Second")},
        {-1, QStringLiteral("/invalid"), QStringLiteral("Invalid")},
        {3, {}, QStringLiteral("Third")}
    });
    QVERIFY(!registry.contains(1));
    QVERIFY(registry.contains(2));
    QVERIFY(registry.contains(3));
    QCOMPARE(registry.project(2).name, QStringLiteral("Second"));
    QCOMPARE(registry.project(2).fullPath, QStringLiteral("/b"));
    QVERIFY(!registry.contains(-1));
}


void DocumentRegistryTest::missingProjectReturnsDefaultValue() {
    UI::DocumentRegistry registry;
    const auto result = registry.project(1234);
    QCOMPARE(result.id, UI::DocumentId(-1));
    QVERIFY(result.fullPath.isEmpty());
    QVERIFY(result.name.isEmpty());
}


void DocumentRegistryTest::supportsLargeDocumentIds() {
    UI::DocumentRegistry registry;
    constexpr UI::DocumentId id = 900000000000LL;
    registry.upsert({id, QStringLiteral("/large"), QStringLiteral("Large ID")});
    QVERIFY(registry.contains(id));
    QCOMPARE(registry.project(id).id, id);
}


QTEST_APPLESS_MAIN(DocumentRegistryTest)
#include "test_document_registry.moc"
