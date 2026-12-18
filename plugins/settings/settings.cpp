/* bzflag
 * Copyright (c) 1993-2026 Tim Riker
 *
 * This package is free software;  you can redistribute it and/or
 * modify it under the terms of the license found in the file
 * named COPYING that should have accompanied this file.
 *
 * THIS PACKAGE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 */

// settings.cpp - the server's settings as JSON at /settings/, for a server
// list or a tool that would otherwise join the game to learn them: the build,
// the protocol, every BZDB variable, what the EVERYONE and VERIFIED groups
// may do, and the loaded plugins where those groups may list them. Nothing in
// it is more than a joining player is told.

#include "bzfsAPI.h"
#include "bzfsHTTPAPI.h"
#include <cstdio>
#include <string>

// A string as a JSON string: quoted, with quotes, backslashes and control
// characters escaped.
static std::string jsonString(const char* text)
{
    std::string out = "\"";
    for (const unsigned char* c = (const unsigned char*)text; c && *c; c++)
    {
        switch (*c)
        {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (*c < 0x20)
            {
                char escaped[8];
                snprintf(escaped, sizeof(escaped), "\\u%04x", *c);
                out += escaped;
            }
            else
                out += (char)*c;
        }
    }
    return out + "\"";
}

static std::string jsonList(const bz_APIStringList* list)
{
    std::string out = "[";
    for (unsigned int i = 0; list && i < list->size(); i++)
    {
        if (i > 0)
            out += ",";
        out += jsonString(list->get(i).c_str());
    }
    return out + "]";
}

// The groups a player may ask about with /groupperms.
static const char* publicGroups[] = { "EVERYONE", "VERIFIED" };

class Settings : public bzhttp_VDir, public bz_Plugin
{
public:
    Settings(): bzhttp_VDir(), bz_Plugin() {}

    const char* Name()
    {
        return "Settings";
    }

    virtual const char* VDirName()
    {
        return "settings";
    }
    virtual const char* VDirDescription()
    {
        return "This server's settings, as JSON";
    }

    void Init(const char* /*commandLine*/)
    {
        bzhttp_RegisterVDir(this, this);
    }

    void Cleanup(void)
    {
        bzhttp_RemoveAllVdirs(this);
        Flush();
    }

    virtual bzhttp_ePageGenStatus GeneratePage(const bzhttp_Request &request, bzhttp_Response &response)
    {
        std::string resource = request.Resource.c_str();
        if (resource != "/settings/" && resource != "/settings")
        {
            response.ReturnCode = e404NotFound;
            response.AddBodyData("Not Found\n");
            return ePageDone;
        }

        std::string body = "{\"version\":";
        body += jsonString(bz_getServerVersion());
        // As the BZFlag list and a client name it: BZFS0221.
        body += ",\"protocol\":";
        body += jsonString((std::string("BZFS") + bz_getProtocolVersion()).c_str());

        body += ",\"bzdb\":{";
        bz_APIStringList* vars = bz_newStringList();
        bz_getBZDBVarList(vars);
        for (unsigned int i = 0; i < vars->size(); i++)
        {
            if (i > 0)
                body += ",";
            body += jsonString(vars->get(i).c_str());
            body += ":";
            body += jsonString(bz_getBZDBString(vars->get(i).c_str()).c_str());
        }
        bz_deleteStringList(vars);
        body += "}";

        body += ",\"groups\":{";
        bz_APIStringList* known = bz_getGroupList();
        bool first = true;
        for (const char* group : publicGroups)
        {
            bool exists = false;
            for (unsigned int i = 0; known && i < known->size(); i++)
            {
                if (known->get(i) == group)
                    exists = true;
            }
            if (!exists)
                continue;
            if (!first)
                body += ",";
            first = false;
            bz_APIStringList* perms = bz_getGroupPerms(group);
            body += jsonString(group);
            body += ":";
            body += jsonList(perms);
            bz_deleteStringList(perms);
        }
        bz_deleteStringList(known);
        body += "}";

        // Only where a player could list them anyway (/listplugins).
        bool listed = false;
        for (const char* group : publicGroups)
        {
            if (bz_groupAllowPerm(group, "listPlugins"))
                listed = true;
        }
        if (listed)
        {
            bz_APIStringList* plugins = bz_newStringList();
            bz_getLoadedPlugins(plugins);
            body += ",\"plugins\":";
            body += jsonList(plugins);
            bz_deleteStringList(plugins);
        }

        body += "}\n";

        response.ReturnCode = e200OK;
        response.DocumentType = eJSON;
        response.ForceNoCache = true;
        response.AddBodyData(body.c_str());
        return ePageDone;
    }
};

BZ_PLUGIN(Settings)


// Local Variables: ***
// mode: C++ ***
// tab-width: 4 ***
// c-basic-offset: 4 ***
// indent-tabs-mode: nil ***
// End: ***
// ex: shiftwidth=4 tabstop=4
