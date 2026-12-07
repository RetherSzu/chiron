-- SPDX-License-Identifier: Apache-2.0
-- Copyright (c) 2026 BuzzY_ & Rether
--
-- sources.lua -- enumerate the sources the format and tidy tasks police.
--
-- Taken from gamegine's ci/lua/sources.lua (branch main), with the roots
-- changed: here they are the trainings, found the way xmake.lua finds them,
-- and the shared headers in include/.

local EXTENSIONS = {"**.cpp", "**.h", "**.hpp", "**.mm", "**.inl"}

-- Translation units only: what clang-tidy is run on.
local TRANSLATION_UNITS = {"**.cpp", "**.mm"}

-- The subjects left out unless asked for by path. xmake.lua builds
-- 'codeforce' and 'leetcode' leniently, as quick algorithm solutions rather
-- than engineering, and keeps the same list: keep the two in step. 'katas' is
-- strict, but holds reimplementations in progress, which would fail every
-- check of the whole repository: chiron-mentor checks one kata with '--path'.
local UNCHECKED = {codeforce = true, leetcode = true, katas = true}

-- The shared headers and runtime sources, checked with the trainings.
local INCLUDE = "include"
local SRC     = "src"

-- Return the paths, relative to the project root, of the trees that are
-- checked by default, sorted: every training of a subject that is not in
-- UNCHECKED, that is every directory whose name starts with its number
-- inside such a top-level subject directory
-- ("graphic-programming/01-training"), include/, and src/.
function roots()
    local result = {}
    for _, subject in ipairs(os.dirs(path.join(os.projectdir(), "*"))) do
        local folder = path.filename(subject)
        if not folder:startswith(".") and not UNCHECKED[folder] then
            for _, dir in ipairs(os.dirs(path.join(subject, "*"))) do
                local name = path.filename(dir)
                if name:match("^%d+") then
                    table.insert(result, path.join(folder, name))
                end
            end
        end
    end
    if os.isdir(path.join(os.projectdir(), INCLUDE)) then
        table.insert(result, INCLUDE)
    end
    if os.isdir(path.join(os.projectdir(), SRC)) then
        table.insert(result, SRC)
    end
    table.sort(result)
    return result
end

-- Return whether the file 'f' matches one of the 'patterns' ("**.cpp").
function _matches(f, patterns)
    local extension = path.extension(f)
    for _, pattern in ipairs(patterns) do
        if extension == pattern:sub(3) then
            return true
        end
    end
    return false
end

-- Add to 'files' the sources under the absolute path 'p' that match the
-- 'patterns': 'p' itself if it is a file, or every matching file beneath it
-- if it is a directory. 'seen' keeps each file from being added twice.
function _collect(p, patterns, files, seen)
    local found = {}
    if os.isfile(p) then
        if _matches(p, patterns) then
            table.insert(found, p)
        end
    else
        for _, pattern in ipairs(patterns) do
            for _, f in ipairs(os.files(path.join(p, pattern))) do
                table.insert(found, f)
            end
        end
    end
    for _, f in ipairs(found) do
        if not seen[f] then
            seen[f] = true
            table.insert(files, f)
        end
    end
end

-- Return the absolute paths of every C++ source and header in the trainings,
-- sorted. 'opt.paths', if given, replaces the default trees: a list of files
-- or directories, relative to the project root or absolute, that may lie
-- outside them (a kata, a lenient subject). A path that does not exist
-- raises, since a caller that names a file expects it to be checked.
function list(opt)
    opt = opt or {}
    local patterns = opt.extensions or EXTENSIONS
    local files = {}
    local seen  = {}
    if opt.paths then
        for _, p in ipairs(opt.paths) do
            local absolute = path.absolute(p, os.projectdir())
            if not os.exists(absolute) then
                raise("%s: no such file or directory", p)
            end
            _collect(absolute, patterns, files, seen)
        end
    else
        for _, dir in ipairs(opt.roots or roots()) do
            local absolute = path.join(os.projectdir(), dir)
            if os.isdir(absolute) then
                _collect(absolute, patterns, files, seen)
            end
        end
    end
    table.sort(files)
    return files
end

-- Return the absolute paths of every translation unit in the trainings, or
-- under 'opt.paths' (see list()).
function translation_units(opt)
    opt = opt or {}
    return list({roots = opt.roots, paths = opt.paths,
                 extensions = TRANSLATION_UNITS})
end
