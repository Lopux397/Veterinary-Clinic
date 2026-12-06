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

// Аналитика данных клиники (только чтение, данные не изменяются).
// Сами данные остаются в Collection<T> (внутри std::vector), а для каждой задачи ниже
// используется тот контейнер STL, который лучше всего ей подходит (см. комментарий над методом).
class ClinicAnalytics
{
public:
    enum class SortKey { Name, Age, Price };

    using AnimalPtr = std::shared_ptr<Animal>;

private:
    const VetClinic& clinic;

    // Рабочая копия списка животных (без нулевых указателей).
    // std::vector: для sort / partial_sort / minmax_element нужны итераторы произвольного доступа.
    std::vector<AnimalPtr> snapshot() const
    {
        std::vector<AnimalPtr> result;
        result.reserve(clinic.getAnimal().size());

        std::copy_if(clinic.getAnimal().begin(), clinic.getAnimal().end(), std::back_inserter(result),
            [](const AnimalPtr& a) { return a != nullptr; });

        return result;
    }

    static std::string toLower(std::string_view text)
    {
        std::string result(text);
        std::transform(result.begin(), result.end(), result.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return result;
    }

    static std::string describe(const Animal& a)
    {
        return std::format("{} '{}' ({}), age {}, owner: {}, checkup: {:.2f}",
            a.getType(), a.getName(), a.getBreed(), a.getAge(), a.getOwner(), a.checkupPrice());
    }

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
    explicit ClinicAnalytics(const VetClinic& clinicTemp) : clinic(clinicTemp) {}

    // Группировка / классификация.
    // std::map: ключ (вид животного) уникален, а группы нужны в алфавитном порядке.
    void groupByType(std::ostream& os = std::cout) const
    {
        std::map<std::string, std::vector<AnimalPtr>> groups;

        std::for_each(clinic.getAnimal().begin(), clinic.getAnimal().end(),
            [&groups](const AnimalPtr& a) { if (a) groups[a->getType()].push_back(a); });

        if (groups.empty())
        {
            os << "No animals.\n";
            return;
        }

        std::for_each(groups.begin(), groups.end(),
            [&os](const auto& group)
            {
                os << group.first << " (" << group.second.size() << "):\n";
                std::for_each(group.second.begin(), group.second.end(),
                    [&os](const AnimalPtr& a) { os << "  - " << describe(*a) << '\n'; });
            });
    }

    // Сортировка. stable_sort сохраняет исходный порядок животных с одинаковым ключом.
    void printSorted(SortKey key, std::ostream& os = std::cout) const
    {
        auto animals = snapshot();

        if (animals.empty())
        {
            os << "No animals.\n";
            return;
        }

        switch (key)
        {
        case SortKey::Name:
            std::stable_sort(animals.begin(), animals.end(),
                [](const AnimalPtr& a, const AnimalPtr& b) { return a->getName() < b->getName(); });
            break;
        case SortKey::Age:
            std::stable_sort(animals.begin(), animals.end(),
                [](const AnimalPtr& a, const AnimalPtr& b) { return a->getAge() > b->getAge(); });
            break;
        case SortKey::Price:
            std::stable_sort(animals.begin(), animals.end(),
                [](const AnimalPtr& a, const AnimalPtr& b) { return a->checkupPrice() > b->checkupPrice(); });
            break;
        }

        int number = 1;
        std::for_each(animals.begin(), animals.end(),
            [&os, &number](const AnimalPtr& a) { os << number++ << ". " << describe(*a) << '\n'; });
    }

    // Топ N по цене осмотра. partial_sort упорядочивает только первые N элементов,
    // что дешевле, чем сортировать всю коллекцию.
    void printTopByPrice(std::size_t n, std::ostream& os = std::cout) const
    {
        auto animals = snapshot();

        if (animals.empty())
        {
            os << "No animals.\n";
            return;
        }

        n = (std::min)(n, animals.size());
        const auto middle = animals.begin() + static_cast<std::ptrdiff_t>(n);

        std::partial_sort(animals.begin(), middle, animals.end(),
            [](const AnimalPtr& a, const AnimalPtr& b) { return a->checkupPrice() > b->checkupPrice(); });

        int number = 1;
        std::for_each(animals.begin(), middle,
            [&os, &number](const AnimalPtr& a) { os << number++ << ". " << describe(*a) << '\n'; });
    }

    // Поиск сразу по нескольким критериям (пустой критерий игнорируется).
    // copy_if + лямбда: результат - новый vector, данные клиники не меняются.
    std::vector<AnimalPtr> findAnimals(std::string_view type, std::string_view owner,
        std::optional<unsigned int> minAge, std::optional<unsigned int> maxAge) const
    {
        const std::string typeLower = toLower(type);
        const std::string ownerLower = toLower(owner);

        std::vector<AnimalPtr> result;

        std::copy_if(clinic.getAnimal().begin(), clinic.getAnimal().end(), std::back_inserter(result),
            [&](const AnimalPtr& a)
            {
                return a
                    && (typeLower.empty() || toLower(a->getType()) == typeLower)
                    && (ownerLower.empty() || toLower(a->getOwner()) == ownerLower)
                    && (!minAge || a->getAge() >= *minAge)
                    && (!maxAge || a->getAge() <= *maxAge);
            });

        return result;
    }

    void printAnimals(const std::vector<AnimalPtr>& animals, std::ostream& os = std::cout) const
    {
        if (animals.empty())
        {
            os << "Nothing found.\n";
            return;
        }

        int number = 1;
        std::for_each(animals.begin(), animals.end(),
            [&os, &number](const AnimalPtr& a) { os << number++ << ". " << describe(*a) << '\n'; });
    }

    // Обращения одного врача (имя целиком, регистр не важен).
    std::vector<Appeals> findAppealsOfVet(std::string_view vetName) const
    {
        const std::string nameLower = toLower(vetName);

        std::vector<Appeals> result;

        std::copy_if(clinic.getAppeals().begin(), clinic.getAppeals().end(), std::back_inserter(result),
            [&nameLower](const Appeals& ap) { return toLower(ap.getVet().getName()) == nameLower; });

        return result;
    }

    void printAppeals(const std::vector<Appeals>& found, std::ostream& os = std::cout) const
    {
        if (found.empty())
        {
            os << "Nothing found.\n";
            return;
        }

        int number = 1;
        std::for_each(found.begin(), found.end(),
            [&os, &number](const Appeals& ap)
            {
                os << "--- Appeal " << number++ << " ---\n" << ap;
            });
    }

    // Подсчёт по условию.
    std::size_t countOlderThan(unsigned int age) const
    {
        return static_cast<std::size_t>(std::count_if(clinic.getAnimal().begin(), clinic.getAnimal().end(),
            [age](const AnimalPtr& a) { return a && a->getAge() > age; }));
    }

    // Минимум и максимум характеристики. minmax_element находит оба значения за один проход.
    void printMinMax(std::ostream& os = std::cout) const
    {
        const auto animals = snapshot();

        if (animals.empty())
        {
            os << "No animals.\n";
            return;
        }

        const auto age = std::minmax_element(animals.begin(), animals.end(),
            [](const AnimalPtr& a, const AnimalPtr& b) { return a->getAge() < b->getAge(); });
        const auto price = std::minmax_element(animals.begin(), animals.end(),
            [](const AnimalPtr& a, const AnimalPtr& b) { return a->checkupPrice() < b->checkupPrice(); });

        os << "Youngest:       " << describe(**age.first) << '\n';
        os << "Oldest:         " << describe(**age.second) << '\n';
        os << "Cheapest check: " << describe(**price.first) << '\n';
        os << "Priciest check: " << describe(**price.second) << '\n';
    }

    void printUniqueOwners(std::ostream& os = std::cout) const
    {
        printUnique(os, "Unique owners", [](const Animal& a) { return a.getOwner(); });
    }

    void printUniqueBreeds(std::ostream& os = std::cout) const
    {
        printUnique(os, "Unique breeds", [](const Animal& a) { return a.getBreed(); });
    }

    // Статистика.
    void printStatistics(std::ostream& os = std::cout) const
    {
        const auto animals = snapshot();

        os << "Veterinarians: " << clinic.getVet().size() << '\n';
        os << "Animals:       " << animals.size() << '\n';
        os << "Appeals:       " << clinic.getAppeals().size() << '\n';

        if (!animals.empty())
        {
            const double totalAge = std::accumulate(animals.begin(), animals.end(), 0.0,
                [](double sum, const AnimalPtr& a) { return sum + a->getAge(); });
            const double totalPrice = std::accumulate(animals.begin(), animals.end(), 0.0,
                [](double sum, const AnimalPtr& a) { return sum + a->checkupPrice(); });
            const double count = static_cast<double>(animals.size());

            os << std::format("Average age:             {:.2f}\n", totalAge / count);
            os << std::format("Total checkup price:     {:.2f}\n", totalPrice);
            os << std::format("Average checkup price:   {:.2f}\n", totalPrice / count);
        }

        // std::unordered_map: нужен только подсчёт по ключу, порядок не важен,
        // а поиск по имени врача в среднем выполняется за O(1).
        std::unordered_map<std::string, std::size_t> appealsByVet;
        std::for_each(clinic.getAppeals().begin(), clinic.getAppeals().end(),
            [&appealsByVet](const Appeals& ap) { ++appealsByVet[ap.getVet().getName()]; });

        if (appealsByVet.empty())
        {
            os << "No appeals yet.\n";
            return;
        }

        // При равенстве побеждает врач с меньшим именем, поэтому результат не зависит от порядка в хеш-таблице.
        const auto busiest = std::max_element(appealsByVet.begin(), appealsByVet.end(),
            [](const auto& a, const auto& b)
            {
                return a.second < b.second || (a.second == b.second && a.first > b.first);
            });

        const auto vetIt = std::find_if(clinic.getVet().begin(), clinic.getVet().end(),
            [&busiest](const Vet& v) { return v.getName() == busiest->first; });

        os << "Busiest vet:   " << busiest->first;
        if (vetIt != clinic.getVet().end())
            os << " (" << vetIt->getSpeciality() << ")";
        os << " - " << busiest->second << " appeal(s)\n";

        const auto idle = std::count_if(clinic.getVet().begin(), clinic.getVet().end(),
            [&appealsByVet](const Vet& v) { return !appealsByVet.contains(v.getName()); });

        os << "Vets without appeals: " << idle << '\n';
    }
};
