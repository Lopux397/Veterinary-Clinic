#include "../headers/clinicAnalytics.h"

namespace
{
    struct TransparentStringHash
    {
        using is_transparent = void;

        std::size_t operator()(std::string_view value) const noexcept
        {
            return std::hash<std::string_view>{}(value);
        }
    };
}

ClinicAnalytics::ClinicAnalytics(const VetClinic& clinicTemp) : clinic(clinicTemp) {}

std::vector<AnimalPtr> ClinicAnalytics::snapshot() const
{
    std::vector<AnimalPtr> result;
    result.reserve(clinic.getAnimal().size());

    std::ranges::copy_if(clinic.getAnimal(), std::back_inserter(result), 
        [](const AnimalPtr& a) { return a != nullptr; });

    return result;
}

std::string ClinicAnalytics::toLower(std::string_view text)
{
    std::string result(text);
    std::ranges::transform(result, result.begin(), 
        [](unsigned char c) { return static_cast<char>(std::tolower(c));});
    return result;
}

std::string ClinicAnalytics::describe(const Animal& a)
{
    return std::format("{} '{}' ({}), age {}, owner: {}, checkup: {:.2f}",
        a.getType(), a.getName(), a.getBreed(), a.getAge(), a.getOwner(), a.checkupPrice());
}

void ClinicAnalytics::groupByType(std::ostream& os) const
{
    std::map<std::string, std::vector<AnimalPtr>, std::less<>> groups;

    std::ranges::for_each(clinic.getAnimal(), 
        [&groups](const AnimalPtr& a) { if (a) groups[a->getType()].push_back(a); });

    if (groups.empty())
    {
        os << "No animals.\n";
        return;
    }

    std::ranges::for_each(groups, 
        [&os](const auto& group)
        {
            os << group.first << " (" << group.second.size() << "):\n";
            std::ranges::for_each(group.second,
                [&os](const AnimalPtr& a) { os << "  - " << describe(*a) << '\n'; });
        });
}

void ClinicAnalytics::printSorted(SortKey key, std::ostream& os) const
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
        std::ranges::stable_sort(animals, 
            [](const AnimalPtr& a, const AnimalPtr& b) { return a->getName() < b->getName(); });
        break;
    case SortKey::Age:
        std::ranges::stable_sort(animals, 
            [](const AnimalPtr& a, const AnimalPtr& b) { return a->getAge() > b->getAge(); });
        break;
    case SortKey::Price:
        std::ranges::stable_sort(animals, 
            [](const AnimalPtr& a, const AnimalPtr& b) { return a->checkupPrice() > b->checkupPrice(); });
        break;
    }

    int number = 1;
    std::ranges::for_each(animals, 
        [&os, &number](const AnimalPtr& a) { os << number++ << ". " << describe(*a) << '\n'; });
}

void ClinicAnalytics::printTopByPrice(std::size_t n, std::ostream& os) const
{
    auto animals = snapshot();

    if (animals.empty())
    {
        os << "No animals.\n";
        return;
    }

    n = (std::min)(n, animals.size());
    const auto middle = animals.begin() + static_cast<std::ptrdiff_t>(n);

    std::ranges::partial_sort(animals, middle, 
        [](const AnimalPtr& a, const AnimalPtr& b) { return a->checkupPrice() > b->checkupPrice(); });

    int number = 1;
    std::for_each(animals.begin(), middle,
        [&os, &number](const AnimalPtr& a) { os << number++ << ". " << describe(*a) << '\n'; });
}

std::vector<AnimalPtr> ClinicAnalytics::findAnimals(std::string_view type, std::string_view owner,
    std::optional<unsigned int> minAge, std::optional<unsigned int> maxAge) const
{
    const std::string typeLower = toLower(type);
    const std::string ownerLower = toLower(owner);
        
    std::vector<AnimalPtr> result;

    std::ranges::copy_if(clinic.getAnimal(), std::back_inserter(result),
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

void ClinicAnalytics::printAnimals(const std::vector<AnimalPtr>& animals, std::ostream& os) const
{
    if (animals.empty())
    {
        os << "Nothing found.\n";
        return;
    }

    int number = 1;
    std::ranges::for_each(animals,
        [&os, &number](const AnimalPtr& a) { os << number++ << ". " << describe(*a) << '\n'; });
}

std::vector<Appeals> ClinicAnalytics::findAppealsOfVet(std::string_view vetName) const
{
    const std::string nameLower = toLower(vetName);

    std::vector<Appeals> result;

    std::ranges::copy_if(clinic.getAppeals(), std::back_inserter(result),
        [&nameLower](const Appeals& ap) { return toLower(ap.getVet().getName()) == nameLower; });

    return result;
}

void ClinicAnalytics::printAppeals(const std::vector<Appeals>& found, std::ostream& os) const
{
    if (found.empty())
    {
        os << "Nothing found.\n";
        return;
    }

    int number = 1;
    std::ranges::for_each(found,
        [&os, &number](const Appeals& ap)
        {
            os << "--- Appeal " << number++ << " ---\n" << ap;
        });
}

std::size_t ClinicAnalytics::countOlderThan(unsigned int age) const
{
    return static_cast<std::size_t>(std::ranges::count_if(clinic.getAnimal(), 
        [age](const AnimalPtr& a) { return a && a->getAge() > age; }));
}

void ClinicAnalytics::printMinMax(std::ostream& os) const
{
    const auto animals = snapshot();

    if (animals.empty())
    {
        os << "No animals.\n";
        return;
    }

    const auto [ageMin , ageMax] = std::ranges::minmax_element(animals,
        [](const AnimalPtr& a, const AnimalPtr& b) { return a->getAge() < b->getAge(); });
    const auto [priceMin, priceMax] = std::ranges::minmax_element(animals,
        [](const AnimalPtr& a, const AnimalPtr& b) { return a->checkupPrice() < b->checkupPrice(); });

    os << "Youngest:       " << describe(**ageMin) << '\n';
    os << "Oldest:         " << describe(**ageMax) << '\n';
    os << "Cheapest check: " << describe(**priceMin) << '\n';
    os << "Priciest check: " << describe(**priceMax) << '\n';
}

void ClinicAnalytics::printUniqueOwners(std::ostream& os) const
{
    printUnique(os, "Unique owners", [](const Animal& a) { return a.getOwner(); });
}

void ClinicAnalytics::printUniqueBreeds(std::ostream& os) const
{
    printUnique(os, "Unique breeds", [](const Animal& a) { return a.getBreed(); });
}

void ClinicAnalytics::printStatistics(std::ostream& os) const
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
        const auto count = static_cast<double>(animals.size());

        os << std::format("Average age:             {:.2f}\n", totalAge / count);
        os << std::format("Total checkup price:     {:.2f}\n", totalPrice);
        os << std::format("Average checkup price:   {:.2f}\n", totalPrice / count);
    }

    // std::unordered_map: нужен только подсчёт по ключу, порядок не важен,
    // а поиск по имени врача в среднем выполняется за O(1).
    std::unordered_map<std::string, std::size_t, TransparentStringHash, std::equal_to<>> appealsByVet;
    std::ranges::for_each(clinic.getAppeals(),
        [&appealsByVet](const Appeals& ap) { ++appealsByVet[ap.getVet().getName()]; });

    if (appealsByVet.empty())
    {
        os << "No appeals yet.\n";
        return;
    }
    
    os << std::endl;
    for (const auto& it : appealsByVet) 
    {
        os << it.first << " : " << it.second << std::endl;
    }
    os << std::endl;

    // При равенстве побеждает врач с меньшим именем, поэтому результат не зависит от порядка в хеш-таблице.
    const auto busiest = std::ranges::max_element(appealsByVet, [](const auto& a, const auto& b)
        {
            return a.second < b.second || (a.second == b.second && a.first > b.first);
        });
    
    const auto vetIt = std::ranges::find_if(clinic.getVet(),
        [&busiest](const Vet& v) { return v.getName() == busiest->first; });

    os << "Busiest vet:   " << busiest->first;
    if (vetIt != clinic.getVet().end())
        os << " (" << vetIt->getSpeciality() << ")";
    os << " - " << busiest->second << " appeal(s)\n";

    const auto idle = std::ranges::count_if(clinic.getVet(), 
        [&appealsByVet](const Vet& v) { return !appealsByVet.contains(v.getName()); });

    os << "Vets without appeals: " << idle << '\n';
}