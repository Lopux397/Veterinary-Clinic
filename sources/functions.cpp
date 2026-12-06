#include "../headers/animal.h"
#include "../headers/dog.h"
#include "../headers/cat.h"
#include "../headers/bird.h"
#include "../headers/rodent.h"
#include "../headers/vet.h"
#include "../headers/appeals.h"
#include "../headers/vetClinic.h"
#include "../headers/clinicAnalytics.h"
#include "../headers/functions.h"
#include "../exception/duplicateException.h"
#include "../exception/incompatibleVetException.h"
#include "../exception/inputFormatException.h"
#include "../exception/invalidDataException.h"
#include "../exception/notFoundException.h"
#include "../exception/outOfRangeException.h"

#include <charconv>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>

#define MIN_MENU_OPTION int(0)
#define MAX_MENU_OPTION int(10)

void clearInput()
{
    std::cin.clear();
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
}

void printMenu()
{
    std::cout << "=============== Menu ================" << std::endl;
    std::cout << "1. Add a veterinarian" << std::endl;
    std::cout << "2. Add an animal" << std::endl;
    std::cout << "3. Schedule an appointment" << std::endl;
    std::cout << "4. Show all doctors" << std::endl;
    std::cout << "5. Show all animals" << std::endl;
    std::cout << "6. Show appointment history" << std::endl;
    std::cout << "7. Remove veterinarian" << std::endl;
    std::cout << "8. Remove the animal" << std::endl;
    std::cout << "9. Create a report" << std::endl;
    std::cout << "10. Analytics (STL)" << std::endl;
    std::cout << "0. Exit" << std::endl;
    std::cout << "=====================================" << std::endl;
}

int readMenuOption()
{
    int option = -1;
    std::cout << "Select the item number: ";
    std::cin >> option;

    if (std::cin.fail())
    {
        if (std::cin.eof())
            return MIN_MENU_OPTION;     // input stream ended (Ctrl+Z / Ctrl+D): behave like "Exit"

        clearInput();
        throw InputFormatException("Menu items must be a number");
    }

    clearInput();
    if (option < MIN_MENU_OPTION || option > MAX_MENU_OPTION)
    {
        throw InputFormatException("The menu items cannot be negative or more menu items");
    }

    std::cout << std::endl;

    return option;
}

void addVeterinarian(VetClinic& clinic)
{
    Vet vet;
    std::cout << "Enter vet data (full name / specialization, each on its own line):" << std::endl;

    try
    {
        std::cin >> vet;
        clinic += vet;
        std::cout << "\nVet added successfully" << std::endl;
    }
    catch (const InvalidDataException& e)
    {
        std::cerr << "\n!!!Invalid data: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Invalid data: " + std::string(e.what()));
    }
    catch (const DuplicateException& e)
    {
        std::cerr << "\n!!!Duplicate exception: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Duplicate exception: " + std::string(e.what()));
    }

    std::cout << std::endl;
}

std::shared_ptr<Animal> readAnimalType()
{
    int type = 0;
    std::cout << "Animal type: 1. Dog  2. Cat  3. Bird  4. Rodent" << std::endl;
    std::cout << "Select the type: ";
    std::cin >> type;

    if (std::cin.fail())
    {
        clearInput();
        throw InputFormatException("Animal type must be a number");
    }

    clearInput();
    if (type < 1 || type > 4)
    {
        throw InputFormatException("The animal type cannot be negative or more menu items");
    }

    switch (type)
    {
    case 1: return std::make_shared<Dog>();
    case 2: return std::make_shared<Cat>();
    case 3: return std::make_shared<Bird>();
    case 4: return std::make_shared<Rodent>();
    default: throw InputFormatException("Unknown animal type");
    }
}

void addAnimal(VetClinic& clinic)
{
    std::shared_ptr<Animal> animal = readAnimalType();
    std::cout << "Enter animal data (" << animal->inputHint() << ", each on its own line):" << std::endl;

    try
    {
        std::cin >> *animal;
        clinic += animal;
        std::cout << "\nAnimal added successfully" << std::endl;
    }
    catch (const InputFormatException& e)
    {
        std::cerr << "\n!!!Input format: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Input format: " + std::string(e.what()));
    }
    catch (const InvalidDataException& e)
    {
        std::cerr << "\n!!!Invalid data: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Invalid data: " + std::string(e.what()));
    }
    catch (const DuplicateException& e)
    {
        std::cerr << "\n!!!Duplicate exception: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Duplicate exception: " + std::string(e.what()));
    }

    std::cout << std::endl;
}

void scheduleAppointment(VetClinic& clinic)
{
    std::string vetName;
    std::string nameAnimal;
    std::string ownerAnimal;
    std::string date;
    std::string diagnosis;
    std::string treatment;

    std::cout << "Enter the vet's name: ";
    std::getline(std::cin, vetName);
    std::cout << "Enter the animal's name: ";
    std::getline(std::cin, nameAnimal);
    std::cout << "Enter the animal's owner: ";
    std::getline(std::cin, ownerAnimal);
    std::cout << "Enter the date: ";
    std::getline(std::cin, date);
    std::cout << "Enter the diagnosis: ";
    std::getline(std::cin, diagnosis);
    std::cout << "Enter the prescribed treatment: ";
    std::getline(std::cin, treatment);

    try
    {
        clinic.setAppeals(vetName, nameAnimal, ownerAnimal, date, diagnosis, treatment);
        std::cout << "\nAppeals added successfully" << std::endl;
    }
    catch (const NotFoundException& e)
    {
        std::cerr << "\n!!!Not found: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Not found: " + std::string(e.what()));
    }
    catch (const IncompatibleVetException& e)
    {
        std::cerr << "\n!!!Incompatible vet: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Incompatible vet: " + std::string(e.what()));
    }
    catch (const InvalidDataException& e)
    {
        std::cerr << "\n!!!Invalid data: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Invalid data: " + std::string(e.what()));
    }

    std::cout << std::endl;
}

void removeVeterinarian(VetClinic& clinic)
{
    std::string name;
    std::cout << "Enter the vet's full name to remove: ";
    std::getline(std::cin, name);

    try
    {
        clinic -= Vet(name, "");
        std::cout << "\nVet removed successfully" << std::endl;
    }
    catch (const NotFoundException& e)
    {
        std::cerr << "\n!!!Not found: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Not found: " + std::string(e.what()));
    }

    std::cout << std::endl;
}

void removeAnimal(VetClinic& clinic)
{
    std::string name;
    std::string owner;

    std::cout << "Enter the animal's name to remove: ";
    std::getline(std::cin, name);
    std::cout << "Enter the owner's name: ";
    std::getline(std::cin, owner);
    std::cout << std::endl;

    try
    {
        clinic.removeAnimal(name, owner);
        std::cout << "Animal removed successfully" << std::endl;
    }
    catch (const NotFoundException& e)
    {
        std::cerr << "\n!!!Not found: " << e.what() << std::endl;
        clinic.logEvent("ERROR: Not found: " + std::string(e.what()));
    }

    std::cout << std::endl;
}

void createReport(const VetClinic& clinic)
{
    if (clinic.repEvent())
        std::cout << "\nReport successfully created\n" << std::endl;
    else
        std::cout << "\nReport was not created\n" << std::endl;
}

namespace
{
    // неотрицательное число из консоли; остаток строки отбрасывается
    long long readNumber(const std::string& prompt)
    {
        long long value = 0;
        std::cout << prompt;
        std::cin >> value;

        if (std::cin.fail())
        {
            if (std::cin.eof())
                throw InputFormatException("Input ended");

            clearInput();
            throw InputFormatException("A number is expected");
        }

        clearInput();
        if (value < 0)
            throw InputFormatException("The number cannot be negative");

        return value;
    }

    unsigned int readAge(const std::string& prompt)
    {
        const long long value = readNumber(prompt);

        if (value > static_cast<long long>((std::numeric_limits<unsigned int>::max)()))
            throw InputFormatException("The age is too large");

        return static_cast<unsigned int>(value);
    }

    // пустая строка означает "без ограничения"
    std::optional<unsigned int> readOptionalAge(const std::string& prompt)
    {
        std::string line;
        std::cout << prompt;
        std::getline(std::cin, line);

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty())
            return std::nullopt;

        unsigned int value = 0;
        
        if (const auto result = std::from_chars(line.data(), line.data() + line.size(), value);
            result.ec != std::errc{} || result.ptr != line.data() + line.size())
                throw InputFormatException("The age must be a non-negative number");

        return value;
    }

    std::string readLine(const std::string& prompt)
    {
        std::string line;
        std::cout << prompt;
        std::getline(std::cin, line);

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        return line;
    }

    void printAnalyticsMenu()
    {
        std::cout << "========= Analytics (STL) ===========" << std::endl;
        std::cout << "1. Group animals by type" << std::endl;
        std::cout << "2. Sorted list of animals" << std::endl;
        std::cout << "3. Top N animals by checkup price" << std::endl;
        std::cout << "4. Search animals by criteria" << std::endl;
        std::cout << "5. Search appeals by vet" << std::endl;
        std::cout << "6. Count animals older than N" << std::endl;
        std::cout << "7. Min / Max (age, checkup price)" << std::endl;
        std::cout << "8. Unique owners and breeds" << std::endl;
        std::cout << "9. Statistics" << std::endl;
        std::cout << "0. Back" << std::endl;
        std::cout << "=====================================" << std::endl;
    }

    int readAnalyticsOption()
    {
        int option = -1;
        std::cout << "Select the item number: ";
        std::cin >> option;

        if (std::cin.fail())
        {
            if (std::cin.eof())
                return 0;           // поток ввода закончился: выходим из подменю

            clearInput();
            throw InputFormatException("Menu items must be a number");
        }

        clearInput();
        if (option < 0 || option > 9)
            throw InputFormatException("The menu items cannot be negative or more menu items");

        return option;
    }
}

void analyticsMenu(const VetClinic& clinic)
{
    const ClinicAnalytics analytics(clinic);
    bool back = false;

    while (!back)
    {
        try
        {
            printAnalyticsMenu();
            const int option = readAnalyticsOption();
            std::cout << std::endl;

            switch (option)
            {
            case 1:
                analytics.groupByType(std::cout);
                clinic.logEvent("INFO: Analytics: animals grouped by type");
                break;
            case 2:
            {
                using enum ClinicAnalytics::SortKey;

                std::cout << "Sort by: 1. Name  2. Age (oldest first)  3. Checkup price (highest first)" << std::endl;
                const long long key = readNumber("Select the key: ");

                if (key < 1 || key > 3)
                    throw InputFormatException("The sort key must be 1, 2 or 3");

                std::cout << std::endl;
                
                if (key == 1) 
                {
                    analytics.printSorted(Name, std::cout);
                }
                if (key == 2)
                {
                    analytics.printSorted(Age, std::cout);
                }
                else if (key == 3)
                {
                    analytics.printSorted(Price, std::cout);
                }
                
                clinic.logEvent("INFO: Analytics: sorted list of animals displayed");
                break;
            }
            case 3:
            {
                const long long n = readNumber("How many animals to show: ");

                std::cout << std::endl;
                analytics.printTopByPrice(static_cast<std::size_t>(n), std::cout);
                clinic.logEvent("INFO: Analytics: top animals by checkup price displayed");
                break;
            }
            case 4:
            {
                std::cout << "Leave a field empty to ignore this criterion." << std::endl;
                const std::string type = readLine("Animal type (Dog / Cat / Bird / Rodent): ");
                const std::string owner = readLine("Owner: ");
                const auto minAge = readOptionalAge("Minimum age: ");
                const auto maxAge = readOptionalAge("Maximum age: ");

                std::cout << std::endl;
                analytics.printAnimals(analytics.findAnimals(type, owner, minAge, maxAge), std::cout);
                clinic.logEvent("INFO: Analytics: animals searched by criteria");
                break;
            }
            case 5:
            {
                const std::string name = readLine("Enter the vet's full name: ");

                std::cout << std::endl;
                analytics.printAppeals(analytics.findAppealsOfVet(name), std::cout);
                clinic.logEvent("INFO: Analytics: appeals searched by vet");
                break;
            }
            case 6:
            {
                const unsigned int age = readAge("Age: ");

                std::cout << "\nAnimals older than " << age << ": " << analytics.countOlderThan(age) << std::endl;
                clinic.logEvent("INFO: Analytics: animals counted by age");
                break;
            }
            case 7:
                analytics.printMinMax(std::cout);
                clinic.logEvent("INFO: Analytics: min/max displayed");
                break;
            case 8:
                analytics.printUniqueOwners(std::cout);
                std::cout << std::endl;
                analytics.printUniqueBreeds(std::cout);
                clinic.logEvent("INFO: Analytics: unique owners and breeds displayed");
                break;
            case 9:
                analytics.printStatistics(std::cout);
                clinic.logEvent("INFO: Analytics: statistics displayed");
                break;
            case 0:
                back = true;
                break;
            default:
                break;
            }
        }
        catch (const InputFormatException& e)
        {
            std::cerr << "\n!!!Input format: " << e.what() << std::endl;
            clinic.logEvent("ERROR: Input format: " + std::string(e.what()));
        }

        std::cout << std::endl;
    }
}

void menu(VetClinic& clinic, bool& end)
{
    printMenu();

    switch (readMenuOption())
    {
    case 1:
        addVeterinarian(clinic);
        break;
    case 2:
        addAnimal(clinic);
        break;
    case 3:
        scheduleAppointment(clinic);
        break;
    case 4:
        clinic.infoVet();
        std::cout << std::endl;
        break;
    case 5:
        clinic.infoAnimal();
        std::cout << std::endl;
        break;
    case 6:
        clinic.infoAppeals();
        std::cout << std::endl;
        break;
    case 7:
        removeVeterinarian(clinic);
        break;
    case 8:
        removeAnimal(clinic);
        break;
    case 9:
        createReport(clinic);
        break;
    case 10:
        analyticsMenu(clinic);
        std::cout << std::endl;
        break;
    case 0:
        end = true;
        break;
    default:
        break;
    }
}
