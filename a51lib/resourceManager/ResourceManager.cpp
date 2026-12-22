#include "ResourceManager.h"
#include <algorithm>
#include <string>
#include <iostream>
#include <cassert>

#include "../io/FileSystem.h"
#include "../strings/StringTable.h"

void ResourceHandleBase::setName(std::string resourceName)
{
    assert(resourceManager);
    resourceManager->addRHandle(*this, resourceName);
}

bool ResourceHandleBase::isLoaded() const
{
    assert(resourceManager);
    return resourceManager->isRHandleLoaded( *this );
}

std::string ResourceHandleBase::getName() const
{
    assert(resourceManager);
    return resourceManager->getRHandleName(*this);
}

void ResourceHandleBase::destroy()
{
    // TODO
}

ResourceManager::ResourceManager()
{
    onDemandLoading = false;
    fs = nullptr;
}

void ResourceManager::init()
{
}

void ResourceManager::setFilesystem(FileSystem* fsIn)
{
    fs = fsIn;
}

void ResourceManager::setRootDirectory(std::string)
{
}

void ResourceManager::setOnDemandLoading(bool)
{
}

void ResourceManager::addRHandle(ResourceHandleBase& rHandle, std::string resourceName)
{
    if (!resourceIdxByName.contains(resourceName)) {
        Resource newRes;
        newRes.state = State::NOT_LOADED;
        newRes.loader = nullptr;
        newRes.data = nullptr;
        newRes.name = resourceName;
        resources.push_back(newRes);
        resourceIdxByName[resourceName] = resources.size() - 1;

        if (!onDemandLoading)
        {
            load(resourceName);
        }
    }
    rHandle.setIndex(resourceIdxByName[resourceName]);
}

std::string ResourceManager::getRHandleName(const ResourceHandleBase& handle)
{
    int i = handle.getIndex();

    if (i == -1) {
        return "";
    }
    const Resource& res = resources.at(i);
    return res.name;
}
    

int ResourceManager::findEntry(std::string resourceName)
{
    assert(false);
    return -1;
}

void* ResourceManager::getPointer(const ResourceHandleBase& handle)
{
    int i = handle.getIndex();

    if (i == -1) {
        return nullptr;
    }

    if (resources[i].data) {
        return resources[i].data;
    }

    return getPointerSlow(handle);
}

void* ResourceManager::getPointerSlow(const ResourceHandleBase& handle)
{
    int i = handle.getIndex();

    if (i == -1) {
        return nullptr;
    }

    if (!resources[i].data) {
        if (onDemandLoading) {
            load(resources[i].name);
        }
    }

    return resources[i].data;
}

// includes the dot
static std::string getFileExtension(const std::string& s)
{
    size_t i = s.rfind('.', s.length());
    if (i != std::string::npos) {
        return s.substr(i, s.length() - i);
    }

    return "";
}

bool ResourceManager::isRHandleLoaded(const ResourceHandleBase& handle)
{
    int i = handle.getIndex();

    if (i == -1) {
        return false;
    }
    const Resource& res = resources.at(i);
    return res.state == State::LOADED;
}

void ResourceManager::load(std::string resourceName)
{
    //std::cout << "Load " << resourceName << std::endl;
    if (!resourceIdxByName.contains(resourceName)) {
        Resource newRes;
        newRes.state = State::NOT_LOADED;
        newRes.loader = nullptr;
        newRes.data = nullptr;
        newRes.name = resourceName;
        resources.push_back(newRes);
        resourceIdxByName[resourceName] = resources.size() - 1;
    }
    Resource& res = resources.at(resourceIdxByName[resourceName]);
    if (res.state == State::LOADED || res.state == State::FAILED_LOAD) {
        // Already done or failed (don't try again)
        return;
    }

    auto extension = getFileExtension(resourceName);
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return std::toupper(c); });

    if (loaders.contains(extension)) {
        ResourceLoader* loader = loaders[extension];
        res.loader = loader;

        int      len = 0;
        uint8_t* fileData = fs->readFile(resourceName, len);
        if (fileData != nullptr) {
            void* resolved = loader->resolve(fileData, len, resourceName);
            if (resolved != nullptr) {
                //std::cout << "Successfully loaded " << resourceName << std::endl;
                res.data = resolved;
                res.state = State::LOADED;
            }
        } else {
            std::cout << "Failed to read file " << resourceName << std::endl;
        }
    } else {
        std::cout << "No Loader for " << extension << std::endl;
    }
    if (res.state != State::LOADED) {
        res.state = State::FAILED_LOAD;
    }
}

void ResourceManager::registerLoader(ResourceLoader* loader)
{
    std::cout << "Registering loader for " << loader->getExtension() << " files" << std::endl;
    loaders[loader->getExtension()] = loader;
}

void* ResourceManager::getResourceData(std::string resourceName)
{
    load(resourceName);
    Resource& res = resources.at(resourceIdxByName[resourceName]);
    if (res.state == State::LOADED){
        return res.data;
    }
    std::cout << "Failed to read file " << resourceName << std::endl;
    return nullptr;
}

void ResourceManager::loadStringTable(std::string tableName, std::string stringbinName)
{
    load(stringbinName);
    Resource& res = resources.at(resourceIdxByName[stringbinName]);
    if (res.state == State::LOADED){
        StringTable* st = (StringTable*)res.data;
        stringTables[tableName] = st;
    }
}

std::wstring ResourceManager::lookupString(std::string tablename, int id)
{
    if (!stringTables.contains(tablename)){
        return L"unknown";
    }

    StringTable* st = stringTables[tablename];
    if (!st){
        std::cerr << "Unknown string table: " << tablename << std::endl;
        return L"unknown";
    }
    return st->lookupStringVal(id);
}

std::wstring ResourceManager::lookupString(std::string tablename, const char* id)
{
    if (!stringTables.contains(tablename)){
        return L"unknown";
    }
    
    StringTable* st = stringTables[tablename];
    if (!st){
        std::cerr << "Unknown string table: " << tablename << std::endl;
        return L"unknown";
    }
    return st->lookupStringVal(id);
}
