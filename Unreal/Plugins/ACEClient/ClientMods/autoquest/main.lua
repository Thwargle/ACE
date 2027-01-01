-- Auto Quest planning API 1. Return a plan only. The host validates each reference
-- and waits for server evidence before advancing or spending an item.
local function plan(s)
    local goal, npc, cell = s.goal, s.npc, s.cell
    local block, room = cell >> 16, cell & 0xffff
    local steps, result = {}, {}
    -- The JSON bridge supplies numbers as doubles (including item IDs).
    local function key(id) return tostring(math.tointeger(id)) end
    local function qty(id) return s.stock[key(id)] or 0 end
    local function have(id) return qty(id) > 0 end
    local function add(kind, output, src, dest, count, camp)
        steps[#steps+1] = { kind=kind, output=output, source=src, target=dest, count=count, camp=camp }
        return steps[#steps]
    end
    local function collect(id, n, camp, search)
        if qty(id) < (n or 1) then add("collect", id, nil, nil, n, camp).search=search end
    end
    local function combine(a, b, id) add("combine", id, a, b) end
    local function talk(i) add("contact").index=i end
    local visits = s.contacts
    local function tower()
        local bosses = not (have(25960) and have(25958) and have(25959))
        local inside, at = block==0x644a, block==0x709d
        local below = inside and room < 0x38d
        local function approach(i) add("approach",0,0,i) end
        local function gates(a,b) for i=a,b do add("gate").index=i end end
        if bosses or not have(25979) or not have(25980) then
            if not below then
                local crest = not have(25972) and not have(25977)
                if crest then
                    if not inside then talk(1) end
                    collect(25977,nil,nil,25957)
                end
                if not inside or crest then
                    if not at or crest then approach(0) end
                    if not at or crest or room < 0x100 or room > 0x103 then approach(1) approach(2) end
                    approach(3)
                end
                if not have(25972) then talk(2) end
                gates(1,8)
            end
            collect(25980)
            if not have(25979) or bosses then
                if not below or room >= 0x1e2 then gates(9,12) end
                collect(25979)
            end
            if bosses then gates(13,s.gates) collect(25960) collect(25958) collect(25959) end
        end
        for i=3,#visits do talk(i) end
    end
    local function scepter()
        if have(80301) then return end
        if not have(37613) then add("approach",80301) collect(37613) end
        collect(80301)
    end
    local function dialogue()
        if s.gates>0 then return tower() end
        if s.gather then
            local started, missing = have(goal), not have(goal)
            for _,v in ipairs(visits) do
                if v.input>0 then
                    if have(v.input) then started=true else missing=true end
                end
            end
            if not started and not s.inside and visits[1].input==0 then talk(1) end
            if npc==28094 and not s.inside and missing then collect(28073) end
            for _,v in ipairs(visits) do if v.input>0 then collect(v.input) end end
            collect(goal)
            for i,v in ipairs(visits) do if v.input>0 then talk(i) end end
        elseif npc==37610 then
            -- Jondor retains the copies. Credit is the three bits of the stamp.
            local c = s.credit&1==0 and not have(37614)
            local e = s.credit&2==0 and not have(37615)
            local r = s.credit&4==0 and not have(37616)
            result.spirits = c and not have(37618)
            if e and not have(37619) or r and not have(80302) then talk(1) end
            if e and not have(37619) then
                if not have(80301) then talk(2) scepter() end
                talk(3)
            end
            if r and not have(80302) then
                if not have(80300) then talk(4) collect(80300) end
                talk(5)
            end
            if c then talk(6) end
            if e then talk(7) end
            if r then talk(8) end
            for i=0,2 do if s.credit & (1<<i)==0 then talk(9+i) end end
        elseif goal==33930 then
            if have(goal) then return end
            local n, started = (#visits-1)//2, false
            for i=2,n+1 do
                started = started or have(visits[i].input) or have(visits[i].output)
            end
            if not started then talk(1) end
            for i=2,n+1 do
                if not started or have(visits[i].input) and not have(visits[i].output) then talk(i) end
            end
            result.replies=0
            for i=2,n+1 do
                if not started or have(visits[i].input) or have(visits[i].output) then
                    talk(i+n)
                    result.replies=result.replies+1
                end
            end
            if result.replies>0 then steps[#steps].output=goal end
        else
            if goal==5126 and have(goal) then return end
            local first=1
            for i,v in ipairs(visits) do if v.output>0 and have(v.output) then first=i+1 end end
            for i=first,#visits do talk(i) end
            if goal==80301 then scepter() end
            if goal==5126 then collect(goal) end
        end
    end
    local function hieromancer()
        local upgrade = s.full and goal<9082
        local color = s.full and goal-(upgrade and 9032 or 9082) or 0
        local stone=9076+color
        local trades, first, second, trials={},{},{},{}
        local function piece(i)
            local raw, crystal, initial = 9094+i,9043+i,9082+3*i+color
            if s.full then
                if have(goal+3*i) then return end
                if upgrade then second[#second+1]={initial,goal+3*i} end
                if have(initial) then return end
                first[#first+1]={raw,initial}
                if have(raw) then return end
                trades[#trades+1]={crystal,raw}
            elseif goal~=crystal then return end
            if not have(crystal) then trials[#trials+1]=crystal end
        end
        piece(1) piece(2) piece(0)
        if goal==9046 and not have(goal) then trials[#trials+1]=goal end
        local stones=#first+#second
        local halls = qty(stone)<stones or goal==9065 and not have(goal)
        local school = (not s.full or #trades>0) and block~=0xbc11 and not s.trial
        if (halls or school) and not have(9042) then
            if not have(9059) then
                if not have(9026) then add("purchase",9026,0,9020).search=9020 end
                collect(9098,nil,nil,7980)
                combine(9098,9026,9059)
            end
            add("attune",9042,9059,9075).search=9071
        end
        if halls then
            collect(stone,stones)
            if goal==9065 then collect(goal) end
        end
        local inside, slip=s.trial,have(9063)
        for _,crystal in ipairs(trials) do
            if not inside then
                if not slip then add("collect",9063) end
                add("enter",0,9063,9056)
                slip=false
            end
            collect(crystal)
            add("exit",0,crystal,9073)
            inside=false
        end
        if inside then add("exit",0,9044,9073) end
        for _,v in ipairs(trades) do add("exchange",v[2],v[1],9056) end
        for _,v in ipairs(first) do combine(stone,v[1],v[2]) end
        for _,v in ipairs(second) do combine(stone,v[1],v[2]) end
    end
    local function banner()
        -- Each tier has four groups of six results in ACE cook_book.
        local clans={
            {11737,11836,11839,11812,11821,11822},
            {11738,11835,11838,11813,11832,11833},
            {11763,11835,11838,11814,11841,11842},
            {11764,11834,11837,11815,11861,11862},
            {11789,11836,11839,11816,11863,11864},
            {11790,11834,11837,11817,11865,11866}
        }
        local reinforced=goal>=11765
        local recipe=goal-(reinforced and 11765 or 11739)
        local clan=clans[1+recipe%6]
        local base=(reinforced and 11771 or 11745)+recipe%6
        local haft=clan[reinforced and 3 or 2]
        local part=({clan[4],0,clan[5],clan[6]})[1+recipe//6]
        if not have(base) then collect(clan[1]) collect(haft,1,s.camps[key(clan[1])]) end
        if part~=0 then collect(part) end
        if not have(base) then combine(haft,clan[1],base) end
        if part~=0 then combine(part,base,goal) end
    end
    if #visits>0 then dialogue()
    elseif npc==9056 then hieromancer()
    elseif goal>0 and not have(goal) then
        if goal==8366 then collect(8364) collect(8365) combine(8364,8365,8366)
        elseif goal==4797 then collect(4793)
        elseif goal>=11739 and goal<=11762 or goal>=11765 and goal<=11788 then banner()
        elseif goal==7886 then
            -- The mine entrance and the cells leading to the Curator use
            -- different keys dropped in separate buildings in Colier.
            if block~=0x1ae then
                collect(1533)
                if not have(1532) or not (have(1538) or have(1537)) then collect(1531) end
            end
            collect(1532)
            if not have(1537) then collect(1538) collect(1537) end
        elseif goal==5016 or goal==5017 then
            if not have(5021) and block~=0x13b then add("visit",5021,0,5024) end
            for i=1,s.controls do add("control").index=i end
        elseif goal==42121 and not have(1250) then
            if not have(1249) then collect(1248) end
            collect(1249) collect(1250)
        elseif goal==2018 or goal==2019 then
            if not have(2193) then add("purchase",2193,0,2047) end
        elseif goal==38047 then collect(1265) collect(1267)
        elseif goal==38046 and not have(1264) then
            if not have(1268) then
                collect(1265)
                if not have(1266) then collect(1267) collect(1266) end
                collect(1268)
            end
            collect(1264)
        elseif goal==6879 then add("visit",0,0,6848) collect(6880)
        end
    end
    result.steps=steps
    return {state=result}
end
return plan
