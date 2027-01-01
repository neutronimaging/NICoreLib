//<LICENSE>

#ifndef XMLTEXT_H
#define XMLTEXT_H

#include <string>

#include <libxml/tree.h>

#include "../include/ModuleException.h"

/// Replaces the characters with a meaning in XML, such as & and <. Reading the file gives the original text.
inline std::string xmlText(const std::string &text)
{
    xmlChar *encoded = xmlEncodeSpecialChars(nullptr,reinterpret_cast<const xmlChar *>(text.c_str()));
    if (encoded==nullptr)
        throw ModuleException("Failed to encode a text for the configuration file",__FILE__,__LINE__);
    const std::string result = reinterpret_cast<const char *>(encoded);
    xmlFree(encoded);
    return result;
}

#endif
