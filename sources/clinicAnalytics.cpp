#include "../headers/clinicAnalytics.h"

ClinicAnalytics::ClinicAnalytics(const VetClinic& clinicTemp) : clinic(clinicTemp) {}

std::vector<AnimalPtr> ClinicAnalytics::snapshot() const
{
    std::vector<AnimalPtr> result;
    result.reserve(clinic.getAnimal().size());

    std::copy_if(clinic.getAnimal().begin(), clinic.getAnimal().end(), std::back_inserter(result),
        [](const AnimalPtr& a) { return a != nullptr; });

    return result;
}

std::string ClinicAnalytics::toLower(std::string_view text)
{
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

std::string ClinicAnalytics::describe(const Animal& a)
{
    return std::format("{} '{}' ({}), age {}, owner: {}, checkup: {:.2f}",
        a.getType(), a.getName(), a.getBreed(), a.getAge(), a.getOwner(), a.checkupPrice());
}

void ClinicAnalytics::groupByType(std::ostream& os) const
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

    std::partial_sort(animals.begin(), middle, animals.end(),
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

void ClinicAnalytics::printAnimals(const std::vector<AnimalPtr>& animals, std::ostream& os) const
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

std::vector<Appeals> ClinicAnalytics::findAppealsOfVet(std::string_view vetName) const
{
    const std::string nameLower = toLower(vetName);

    std::vector<Appeals> result;

    std::copy_if(clinic.getAppeals().begin(), clinic.getAppeals().end(), std::back_inserter(result),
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
    std::for_each(found.begin(), found.end(),
        [&os, &number](const Appeals& ap)
        {
            os << "--- Appeal " << number++ << " ---\n" << ap;
        });
}

std::size_t ClinicAnalytics::countOlderThan(unsigned int age) const
{
    return static_cast<std::size_t>(std::count_if(clinic.getAnimal().begin(), clinic.getAnimal().end(),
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

    const auto age = std::minmax_element(animals.begin(), animals.end(),
        [](const AnimalPtr& a, const AnimalPtr& b) { return a->getAge() < b->getAge(); });
    const auto price = std::minmax_element(animals.begin(), animals.end(),
        [](const AnimalPtr& a, const AnimalPtr& b) { return a->checkupPrice() < b->checkupPrice(); });

    os << "Youngest:       " << describe(**age.first) << '\n';
    os << "Oldest:         " << describe(**age.second) << '\n';
    os << "Cheapest check: " << describe(**price.first) << '\n';
    os << "Priciest check: " << describe(**price.second) << '\n';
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