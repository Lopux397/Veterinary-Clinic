#pragma once

#include "../headers/vetClinic.h"
#include "../headers/animal.h"
#include "../headers/appeals.h"
#include "../headers/vet.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <format>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

using AnimalPtr = std::shared_ptr<Animal>;

// Аналитика данных клиники (только чтение, данные не изменяются).
// Сами данные остаются в Collection<T> (внутри std::vector), а для каждой задачи ниже
// используется тот контейнер STL, который лучше всего ей подходит (см. комментарий над методом).
class ClinicAnalytics
{
public:
    enum class SortKey { Name, Age, Price };

private:
    const VetClinic& clinic;

    // Рабочая копия списка животных (без нулевых указателей).
    // std::vector: для sort / partial_sort / minmax_element нужны итераторы произвольного доступа.
    std::vector<AnimalPtr> snapshot() const;

    static std::string toLower(std::string_view text);

    static std::string describe(const Animal& a);

    // std::set: нужны только уникальные значения, и они сразу получаются отсортированными.
    template<typename Extractor>
    void printUnique(std::ostream& os, std::string_view title, Extractor extract) const
    {
        std::set<std::string> values;

        std::transform(clinic.getAnimal().begin(), clinic.getAnimal().end(),
            std::inserter(values, values.end()),
            [&extract](const AnimalPtr& a) { return extract(*a); });

        os << title << " (" << values.size() << "):\n";
        std::for_each(values.begin(), values.end(),
            [&os](const std::string& value) { os << "  - " << value << '\n'; });
    }

public:
    explicit ClinicAnalytics(const VetClinic& clinicTemp);

    // Группировка / классификация.
    // std::map: ключ (вид животного) уникален, а группы нужны в алфавитном порядке.
    void groupByType(std::ostream& os) const;

    // Сортировка. stable_sort сохраняет исходный порядок животных с одинаковым ключом.
    void printSorted(SortKey key, std::ostream& os) const;

    // Топ N по цене осмотра. partial_sort упорядочивает только первые N элементов,
    // что дешевле, чем сортировать всю коллекцию.
    void printTopByPrice(std::size_t n, std::ostream& os) const;

    // Поиск сразу по нескольким критериям (пустой критерий игнорируется).
    // copy_if + лямбда: результат - новый vector, данные клиники не меняются.
    std::vector<AnimalPtr> findAnimals(std::string_view type, std::string_view owner,
        std::optional<unsigned int> minAge, std::optional<unsigned int> maxAge) const;

    void printAnimals(const std::vector<AnimalPtr>& animals, std::ostream&) const;

    // Обращения одного врача (имя целиком, регистр не важен).
    std::vector<Appeals> findAppealsOfVet(std::string_view vetName) const;

    void printAppeals(const std::vector<Appeals>& found, std::ostream&) const;

    // Подсчёт по условию.
    std::size_t countOlderThan(unsigned int age) const;

    // Минимум и максимум характеристики. minmax_element находит оба значения за один проход.
    void printMinMax(std::ostream& os) const;

    void printUniqueOwners(std::ostream& os) const;

    void printUniqueBreeds(std::ostream& os) const;

    // Статистика.
    void printStatistics(std::ostream& ost) const;
};
