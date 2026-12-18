# Snapshot the ordered desktop IDs before any launcher runs.
desktop_ids() {
  sed -nE 's/^  desktop [0-9]+ : (\{[[:xdigit:]-]{36}\})$/\1/p'
}

snapshot_desktops() {
  local report
  report=$(diag) || {
    if grep -Fxq 'virtual desktops: UNAVAILABLE' <<< "$report"; then return 2; fi
    return 1
  }
  original_count=$(sed -n 's/^desktop count : //p' <<< "$report")
  original_current=$(sed -n 's/^current       : //p' <<< "$report")
  original_ids=$(desktop_ids <<< "$report")
  [[ $original_count =~ ^[1-9][0-9]*$ && $original_current =~ ^[1-9][0-9]*$ ]] &&
    (( original_current <= original_count )) &&
    [[ $(grep -c '^{' <<< "$original_ids") == "$original_count" ]]
}

restore_desktops() {
  local expected_growth=$1 report count ids
  report=$(diag) || return 1
  count=$(sed -n 's/^desktop count : //p' <<< "$report")
  ids=$(desktop_ids <<< "$report")
  [[ $count =~ ^[1-9][0-9]*$ && $(grep -c '^{' <<< "$ids") == "$count" ]] || return 1
  [[ $(head -n "$original_count" <<< "$ids") == "$original_ids" ]] || return 1
  if (( count != original_count )); then
    (( count == original_count + expected_growth )) || return 1
    trim_desktops "$original_count" || return 1
  fi
  # --cleanup-desktops switches to desktop 1, even when keeping several.
  if [[ $(diag_current) != "$original_current" ]]; then
    switch_back "$original_current" || return 1
  fi
  report=$(diag) || return 1
  [[ $(desktop_ids <<< "$report") == "$original_ids" &&
     $(sed -n 's/^desktop count : //p' <<< "$report") == "$original_count" &&
     $(sed -n 's/^current       : //p' <<< "$report") == "$original_current" ]]
}
