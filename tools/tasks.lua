-- SPDX-License-Identifier: Apache-2.0
-- Copyright (c) 2026 BuzzY_ & Rether
--
-- tasks.lua -- the format and lint entry points, exposed as xmake tasks.
--
-- Taken from gamegine's ci/tasks.lua (branch main): only the format and tidy
-- tasks, since the trainings have no CI of their own. Included from the root
-- xmake.lua.
--
--   xmake format         fix source formatting (overrides xmake's plugin)
--   xmake check-format   check, or fix, source formatting
--   xmake tidy           static analysis (clang-tidy), '--fix' to apply
--   xmake verify         format + release + asan/ubsan + tsan + tidy on a training
--
-- All three take '--path=<file or directory>[:...]' to work on those paths
-- only, which may lie outside the trees checked by default (see
-- lua/sources.lua). 'tidy' also takes '--database=<directory>' to read
-- compile_commands.json from there rather than from the project root.

-- ---------------------------------------------------------- check-format ---

task("check-format")
    set_category("plugin")
    set_menu {
        usage       = "xmake check-format [--fix] [--path=PATHS]",
        description = "Check first-party sources against .clang-format "
                      .. "and the BDE rules it cannot express, and report "
                      .. "the naming rule no formatter can apply.",
        options = {
            {nil, "fix", "k", nil, "Rewrite files in place instead of "
                                   .. "reporting them."},
            {nil, "path", "kv", nil, "Check only these files or "
                                     .. "directories, separated by '"
                                     .. path.envsep() .. "', even outside "
                                     .. "the trees checked by default."},
        }
    }
    on_run(function ()
        import("style", {rootdir = path.join(os.scriptdir(), "lua")})
        import("core.base.option")
        import("sources", {rootdir = path.join(os.scriptdir(), "lua")})
        -- clang-format, then the BDE pass for the rules clang-format cannot
        -- keep. The editor's format-on-save runs clang-format alone and
        -- undoes those; this puts them back.
        import("formatter", {rootdir = path.join(os.scriptdir(), "lua")})

        -- Not 'clang-format' from PATH: the llvm@<n> keg on PATH may carry
        -- another major than the pinned one (see formatter.lua).
        local program, found = formatter.find()
        if not program then
            raise("clang-format is not available: %s", found)
        end
        local version = {value = found}
        -- Checked before any file is: a different version reports files as
        -- unformatted that are fine, which reads as a problem in the code.
        local problem = formatter.version_problem(version.value)
        if problem then
            raise("%s", problem)
        end

        local paths = option.get("path")
        local files = sources.list({paths = paths and path.splitenv(paths)})
        if #files == 0 then
            -- Paths the caller named hold nothing to check: say so, since
            -- passing would read as those files being fine.
            if paths then
                raise("no C++ sources under: %s", paths)
            end
            style.say("${warn}no first-party sources yet; nothing to "
                   .. "check")
            return
        end

        local fix = option.get("fix")
        local offenders = {}
        local naming = {}

        for _, f in ipairs(files) do
            local original = io.readfile(f)
            local text, reason = formatter.format_text(original, f)
            if text == nil then
                raise("%s: %s", path.relative(f, os.projectdir()), reason)
            end
            if text ~= original then
                if fix then
                    io.writefile(f, text)
                else
                    table.insert(offenders, f)
                end
            end
            -- Looked at in the formatted text, which is what the file holds
            -- once formatted. Nothing rewrites these, in either mode: a
            -- rename has to follow the uses.
            for _, problem in ipairs(formatter.problems(text)) do
                table.insert(naming, {file = f, problem = problem})
            end
        end

        if fix then
            style.say("${ok}formatted %d file(s): clang-format %s, then the "
                   .. "BDE pass", #files, version.value)
        end
        for _, f in ipairs(offenders) do
            style.say("${bad}needs formatting${reset} %s",
                   path.relative(f, os.projectdir()))
        end
        for _, n in ipairs(naming) do
            style.say("${bad}naming${reset} %s:%d: %s",
                   path.relative(n.file, os.projectdir()), n.problem.line,
                   n.problem.message)
        end

        local failures = {}
        if #offenders > 0 then
            table.insert(failures, ("%d of %d file(s) are not formatted; run "
                                    .. "'xmake format'"):format(#offenders,
                                                                #files))
        end
        if #naming > 0 then
            table.insert(failures, ("%d naming problem(s) to fix by hand: "
                                    .. "no formatter renames"):format(#naming))
        end
        if #failures > 0 then
            raise("%s", table.concat(failures, "; "))
        end
        if not fix then
            style.say("${ok}%d file(s) formatted correctly "
                   .. "(clang-format %s)", #files, version.value)
        end
    end)
task_end()

-- ---------------------------------------------------------------- format ---

-- Overrides xmake's built-in 'format' plugin, which runs clang-format ALONE
-- and would undo the BDE tags and banners just before a push. A project
-- task of the same name takes precedence (checked on xmake 3.1.1), so the
-- obvious command does the right thing.
task("format")
    set_category("plugin")
    set_menu {
        usage       = "xmake format [--path=PATHS]",
        description = "Format first-party sources: clang-format, then the "
                      .. "BDE pass. Same as 'xmake check-format --fix'.",
        options = {
            {nil, "path", "kv", nil, "Format only these files or "
                                     .. "directories, separated by '"
                                     .. path.envsep() .. "'."},
        }
    }
    on_run(function ()
        import("core.base.option")
        import("core.base.task")
        task.run("check-format", {fix = true, path = option.get("path")})
    end)
task_end()


-- ------------------------------------------------------------------ tidy ---

task("tidy")
    set_category("plugin")
    set_menu {
        usage       = "xmake tidy [--fix] [--path=PATHS] [--database=DIR]",
        description = "Static analysis of first-party C++ (clang-tidy).",
        options = {
            {nil, "fix", "k", nil, "Apply clang-tidy's suggested fixes."},
            {nil, "path", "kv", nil, "Analyse only the translation units "
                                     .. "under these files or directories, "
                                     .. "separated by '" .. path.envsep()
                                     .. "'."},
            {nil, "database", "kv", nil, "Read compile_commands.json from "
                                         .. "this directory rather than "
                                         .. "from the project root."},
        }
    }
    on_run(function ()
        import("style", {rootdir = path.join(os.scriptdir(), "lua")})
        import("core.base.option")
        import("probe",   {rootdir = path.join(os.scriptdir(), "lua")})
        import("sources", {rootdir = path.join(os.scriptdir(), "lua")})

        -- Homebrew keeps clang-tidy out of PATH because it would shadow
        -- Apple's clang; look there before giving up.
        local candidates = {
            "clang-tidy",
            "/opt/homebrew/opt/llvm/bin/clang-tidy",
            "/usr/local/opt/llvm/bin/clang-tidy",
        }
        local tidy
        for _, c in ipairs(candidates) do
            if probe.run(c, {"--version"}).status == "OK" then
                tidy = c
                break
            end
        end
        if not tidy then
            raise("clang-tidy not found. Tried: %s",
                  table.concat(candidates, ", "))
        end

        -- clang-tidy needs the real compile flags. xmake keeps
        -- compile_commands.json up to date at the project root; '--database'
        -- names another directory, such as the one chiron-mentor writes for
        -- its own builds, which leave the root one alone.
        local directory = option.get("database")
        directory = directory and path.absolute(directory, os.projectdir())
                    or os.projectdir()
        local database = path.join(directory, "compile_commands.json")
        if not os.isfile(database) then
            raise("%s is missing; run 'xmake build' first", database)
        end

        local paths = option.get("path")
        local units = sources.translation_units(
                          {paths = paths and path.splitenv(paths)})
        if #units == 0 then
            if paths then
                raise("no translation units under: %s", paths)
            end
            style.say("${warn}no first-party translation units yet; "
                   .. "nothing to analyse")
            return
        end

        local failed = 0
        for _, unit in ipairs(units) do
            local relative = path.relative(unit, os.projectdir())
            local argv = {"--config-file="
                          .. path.join(os.projectdir(), ".clang-tidy"),
                          "-p", directory, "--quiet"}
            if option.get("fix") then
                table.insert(argv, "--fix")
            end
            table.insert(argv, unit)

            -- allow_empty because clang-tidy prints nothing when clean;
            -- accept 1 so its findings arrive as output rather than as a
            -- failed probe, which is what lets them be reported per file.
            local record = probe.run(tidy, argv,
                                     {lines = true, stream = "both",
                                      allow_empty = true, accept = {0, 1},
                                      timeout = 300000})
            if record.status ~= "OK" then
                failed = failed + 1
                style.say("${bad}FAIL${reset} %s ${dim}(clang-tidy could not "
                          .. "run)${reset}", relative)
                style.say("${dim}       %s${reset}", record.reason or "")
            else
                -- A finding usually lives in a HEADER the unit included, not
                -- in the unit itself. Reporting only the unit sends the
                -- reader to the wrong file, so each finding names its own.
                local findings = {}
                for line in tostring(record.value):gmatch("[^\n]+") do
                    if line:find("error:") or line:find("warning:") then
                        table.insert(findings, line)
                    end
                end
                if #findings == 0 then
                    style.say("${ok}ok${reset}   %s", relative)
                else
                    failed = failed + 1
                    style.say("${bad}FAIL${reset} %s ${dim}(%d finding(s))"
                              .. "${reset}", relative, #findings)
                    for _, line in ipairs(findings) do
                        style.say("${dim}       %s${reset}", line)
                    end
                end
            end
        end

        if failed > 0 then
            raise("%d translation unit(s) have findings", failed)
        end
        style.say("${ok}%d translation unit(s) clean", #units)
    end)
task_end()


-- ---------------------------------------------------------------- verify ---

task("verify")
    set_category("plugin")
    set_menu {
        usage       = "xmake verify <subject> <nn> [exercise] [--no-tsan] [--no-tidy]",
        description = "Verify a training across check-format, release, "
                      .. "asan+ubsan, tsan, and clang-tidy without altering "
                      .. "the active xmake configuration.",
        options = {
            {nil, "no-tsan", "k", nil, "Skip the ThreadSanitizer run."},
            {nil, "no-tidy", "k", nil, "Skip the clang-tidy check."},
            {nil, "args",    "vs", nil, "Subject, training number, and "
                                        .. "optional exercise name."},
        }
    }
    on_run(function ()
        import("style", {rootdir = path.join(os.scriptdir(), "lua")})
        import("core.base.option")
        import("core.base.task")
        import("core.project.project")

        local args     = option.get("args") or {}
        local subject  = args[1]
        local number   = args[2]
        local exercise = args[3]
        if not subject or not number then
            raise("usage: xmake verify <subject> <nn> [exercise] "
                  .. "[--no-tsan] [--no-tidy]")
        end

        -- Find the matching training directory on disk.
        local training_dir
        for _, dir in ipairs(os.dirs(path.join(os.projectdir(), "*"))) do
            local folder = path.filename(dir)
            if not folder:startswith(".") and folder:match("^[^-]+") == subject then
                for _, tdir in ipairs(os.dirs(path.join(dir, "*"))) do
                    if path.filename(tdir):match("^(%d+)") == number then
                        training_dir = path.relative(tdir, os.projectdir())
                        break
                    end
                end
            end
        end
        if not training_dir then
            raise("no training directory found for '%s %s'", subject, number)
        end

        -- Resolve the target binary name(s) under this training.
        local prefix  = subject .. "-" .. number .. "-"
        local targets = {}
        if exercise then
            local name = prefix .. exercise
            if not project.target(name) then
                raise("target '%s' not found", name)
            end
            table.insert(targets, name)
        else
            for name, _ in pairs(project.targets()) do
                if name:startswith(prefix) then
                    table.insert(targets, name)
                end
            end
            table.sort(targets)
            if #targets == 0 then
                raise("no targets found for '%s %s'", subject, number)
            end
        end

        local failures = {}

        local function run_step(label, fn)
            local ok, err = try {
                function ()
                    fn()
                    return true
                end,
                catch {
                    function (e)
                        return false, tostring(e)
                    end
                }
            }
            if ok then
                style.say("${ok}PASS${reset} %s", label)
            else
                style.say("${bad}FAIL${reset} %s", label)
                if err and #err > 0 then
                    style.say("${dim}     %s${reset}", err)
                end
                table.insert(failures, label)
            end
        end

        local function run_mode(mode)
            local builddir = path.join("build", ".verify", mode)
            local cfgdir   = path.join(builddir, ".xmake")
            local envs     = {
                XMAKE_CONFIGDIR   = path.absolute(cfgdir, os.projectdir()),
                CHIRON_VERIFY_RUN = "1",
            }
            local xmake_bin = os.programfile()
            os.execv(xmake_bin, {"f", "-m", mode, "-o", builddir, "-y", "-q"},
                     {envs = envs})
            for _, tname in ipairs(targets) do
                os.execv(xmake_bin, {"build", "-q", tname}, {envs = envs})
                os.execv(xmake_bin, {"run", tname}, {envs = envs})
            end
        end

        run_step("check-format (" .. training_dir .. ")", function ()
            task.run("check-format", {path = training_dir})
        end)

        run_step("release (" .. table.concat(targets, ", ") .. ")", function ()
            run_mode("release")
        end)

        run_step("asan+ubsan (" .. table.concat(targets, ", ") .. ")", function ()
            run_mode("asan")
        end)

        if not option.get("no-tsan") then
            run_step("tsan (" .. table.concat(targets, ", ") .. ")", function ()
                run_mode("tsan")
            end)
        end

        if not option.get("no-tidy") then
            run_step("clang-tidy (" .. training_dir .. ")", function ()
                local builddir = path.join("build", ".verify", "release")
                local cfgdir   = path.join(builddir, ".xmake")
                local envs     = {
                    XMAKE_CONFIGDIR   = path.absolute(cfgdir, os.projectdir()),
                    CHIRON_VERIFY_RUN = "1",
                }
                os.execv(os.programfile(),
                         {"project", "-k", "compile_commands", builddir},
                         {envs = envs})
                task.run("tidy", {path = training_dir, database = builddir})
            end)
        end

        if #failures > 0 then
            raise("verify failed: %s", table.concat(failures, ", "))
        end
        style.say("${ok}verify clean${reset} (%s)", training_dir)
    end)
task_end()
