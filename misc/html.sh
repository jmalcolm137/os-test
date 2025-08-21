#!/bin/sh
set -e

enable_footer=true
enable_header=true
unset expectations_directory
unset footer
unset header
html_directory=html
index_html=index.html
unset introduction
legend=false
os_directory=out
os_list="."
unset page
unset suite_list
suite_overview=false
suites_directory=.

dashdash=
previous_option=
for argument do
  if test -n "$previous_option"; then
    eval $previous_option=\$argument
    previous_option=
    continue
  fi

  case $argument in
  *=?*) parameter=$(expr "X$argument" : '[^=]*=\(.*\)' || true) ;;
  *=)   parameter= ;;
  *)    parameter=yes ;;
  esac

  case $dashdash$argument in
  --) dashdash=yes ;;
  --disable-footer) enable_footer=false ;;
  --disable-header) enable_header=false ;;
  --enable-legend) legend=true ;;
  --enable-suites-overview) suite_overview=true ;;
  --expectations-directory=*) expectations_directory=$parameter ;;
  --expectations-directory) previous_option=expectations_directory ;;
  --footer=*) footer=$parameter ;;
  --footer) previous_option=footer ;;
  --header=*) header=$parameter ;;
  --header) previous_option=header ;;
  --html-directory=*) html_directory=$parameter ;;
  --html-directory) previous_option=html_directory ;;
  --index-html=*) index_html=$parameter ;;
  --index-html) previous_option=index_html ;;
  --introduction=*) introduction=$parameter ;;
  --introduction) previous_option=introduction ;;
  --os-directory=*) os_directory=$parameter ;;
  --os-directory) previous_option=os_directory ;;
  --os-list=*) os_list=$parameter ;;
  --os-list) previous_option=os_list ;;
  --page=*) page=$parameter ;;
  --page) previous_option=page ;;
  --suite-list=*) suite_list=$parameter ;;
  --suite-list) previous_option=suite_list ;;
  --suites-directory=*) suites_directory=$parameter ;;
  --suites-directory) previous_option=suites_directory ;;
  -*) echo "$0: unrecognized option $argument" >&2
      exit 1 ;;
  *)
    echo "$0: unexpected extra operand $argument" >&2
    exit 1
    ;;
  esac
done

if test -n "$previous_option"; then
  echo "$0: option '$argument' requires an argument" >&2
  exit 1
fi

export LC_COLLATE=C

if [ -z "${suite_list+x}" ]; then
  suite_list=$(cat -- "$suites_directory/misc/suites.list")
fi

if [ -z "${page+x}" ]; then
  for suite in $suite_list; do
    "$0" \
         $(if ! $enable_footer; then echo --disable-footer; fi) \
         $(if ! $enable_header; then echo --disable-header; fi) \
         $(if $legend; then echo --enable-legend; fi) \
         ${expectations_directory+--expectations-directory="$expectations_directory"} \
         ${footer+--footer="$footer"} \
         ${header+--header="$header"} \
         ${html_directory+--html-directory="$html_directory"} \
         ${index_html+--index-html="$index_html"} \
         ${os_directory+--os-directory="$os_directory"} \
         ${os_list+--os-list="$os_list"} \
         ${suites_directory+--suites-directory="$suites_directory"} \
         --page="$suite/index.html" \
         --suite-list="$suite" &
  done
  wait
  page=index.html
  suite_overview=true
fi

# TODO: Replace . with local and always use out.
if [ "$os_list" = . ]; then
  os_list_local=$(uname -s | tr '[:upper:]' '[:lower:]')
else
  os_list_local="$os_list"
fi

page_directory=$(dirname -- "$html_directory/$page")
mkdir -p -- "$page_directory"
echo "> $html_directory/$page"
exec > "$html_directory/$page"

if [ "$page" = index.html ]; then
  mkdir "$html_directory/misc"
  cp -t "$html_directory/misc" "$suites_directory"/misc/*.h
fi

check_result() {
  if [ -n "$expectations_directory" ]; then
    expect_dir="$expectations_directory/$1"
  else
    expect_dir="$1.expect"
  fi
  for expectation in "$1.expect/$2.unknown."*; do
    if [ -e "$expectation" ]; then
      if cmp -s "$expectation" "$3"; then
        rm -f "unused.$expectation"
        echo unknown
        return
      fi
    fi
  done
  for expectation in "$1.expect/$2."*; do
    if [ -e "$expectation" ]; then
      if cmp -s "$expectation" "$3"; then
        rm -f "unused.$expectation"
        echo good
        return
      fi
    fi
  done
  if [ "$(echo "$1.expect/$2."*)" = "$1.expect/$2.*" ]; then
    echo unrated
  else
    echo bad
  fi
}

if which sha256sum > /dev/null 2>&1; then
  checksum=sha256sum
elif which sha256 > /dev/null 2>&1; then
  checksum=sha256
elif which sha1 > /dev/null 2>&1; then
  checksum=sha1
elif which md5 > /dev/null 2>&1; then
  checksum=md5
else
  checksum=sha256sum
fi

if [ -n "${header+x}" ]; then
  cat "$header"
elif $enable_header; then
  cat << \EOF
<!DOCTYPE html>
<html lang="en">
  <head>
    <meta charset="utf-8" />
    <meta name="viewport" content="width=device-width, initial-scale=1" />
    <style>
table.big-comparison {
	background-color: #EEEEEE;
	margin-left: auto;
	margin-right: auto;
	font-size: 90%;
}

table.big-comparison tr th {
	padding-left: 0.1em;
	padding-right: 0.1em;
	padding-top: 0.5em;
	padding-bottom: 0.5em;
	text-align: center;
}

table.big-comparison tr td {
	padding-left: 0.1em;
	padding-right: 0.1em;
	padding-top: 0.5em;
	padding-bottom: 0.5em;
	text-align: center;
}

.score {
	font-size: 125%;
}
.score > a {
	color: #000030;
}
.good {
	background-color: #80FF80;
}

.good-1 {
	background-color: #40BF80;
}

.good-2 {
	background-color: #80BF80;
}

.good-3 {
	background-color: #80BF40;
}

.good-4 {
	background-color: #40BF40;
}

.good-5 {
	background-color: #409F40;
}

.bad {
	background-color: #FF8080;
}

.bad-1 {
	background-color: #FF8080;
}

.bad-2 {
	background-color: #FF6080;
}

.bad-3 {
	background-color: #FF8060;
}

.bad-4 {
	background-color: #FF6060;
}

.bad-5 {
	background-color: #BF6060;
}

.unknown {
	background-color: #8080FF;
}

.unknown-1 {
	background-color: #8080BF;
}

.unknown-2 {
	background-color: #6080BF;
}

.unknown-3 {
	background-color: #8060BF;
}

.unknown-4 {
	background-color: #6060BF;
}

.unknown-5 {
	background-color: #60609F;
}

.unrated {
	background-color: #D0D0D0;
}

.unrated-1 {
	background-color: #C0D0D0;
}

.unrated-2 {
	background-color: #D0C0D0;
}

.unrated-3 {
	background-color: #D0D0C0;
}

.unrated-4 {
	background-color: #C0C0D0;
}

.unrated-5 {
	background-color: #D0C0C0;
}
    </style>
    <title>os-test</title>
  </head/>
  <body>
    <article>
EOF
fi

link_parent_pages() {
  if [ "$(dirname -- "$1")" = . ]; then
    if [ -n "$2" ]; then printf '<a href="%s">' "$2$index_html"; fi
    printf 'os-test'
    if [ -n "$2" ]; then printf '</a>'; fi
  else
    link_parent_pages "$(dirname -- "$1")" "../$2"
    printf ' &gt; '
    if [ -n "$2" ]; then printf '<a href="%s">' "$2$index_html"; fi
    printf '%s' "$(dirname -- "$1")"
    if [ -n "$2" ]; then printf '</a>'; fi
  fi
}

printf "      <h1>"
link_parent_pages "$page" ''
printf "</h1>\n"

if [ -n "${introduction+x}" ]; then
  cat "$introduction"
fi

outcomes='good bad unknown'
outcomes_unrated="$outcomes unrated"

if ! $suite_overview && $legend; then
  cat << EOF
      <h2 id="legend"><a href="#legend">Legend</a></h2>
      <table class="big-comparison">
        <tr>
          <th></th>
          <th>Unanimous</th>
          <th>Result kind 1</th>
          <th>Result kind 2</th>
          <th>Result kind 3</th>
          <th>Result kind 4</th>
          <th>Result kind 5</th>
        </tr>
        <tr>
          <th>Good</th>
          <td class="good">Good unanimous</td>
          <td class="good-1">Good result kind 1</td>
          <td class="good-2">Good result kind 2</td>
          <td class="good-3">Good result kind 3</td>
          <td class="good-4">Good result kind 4</td>
          <td class="good-5">Good result kind 5</td>
        </tr>
        <tr>
          <th>Unknown</th>
          <td class="unknown">Unknown unanimous</td>
          <td class="unknown-1">Unknown result kind 1</td>
          <td class="unknown-2">Unknown result kind 2</td>
          <td class="unknown-3">Unknown result kind 3</td>
          <td class="unknown-4">Unknown result kind 4</td>
          <td class="unknown-5">Unknown result kind 5</td>
        </tr>
        <tr>
          <th>Bad</th>
          <td class="bad">Bad unanimous</td>
          <td class="bad-1">Bad result kind 1</td>
          <td class="bad-2">Bad result kind 2</td>
          <td class="bad-3">Bad result kind 3</td>
          <td class="bad-4">Bad result kind 4</td>
          <td class="bad-5">Bad result kind 5</td>
        </tr>
      </table>
      <p><b>Good.</b> A cell is good if its output belongs to the set of
         expected valid outputs for that test, as determined by the applicable
         standards, specifications, expected behavior, or the interpretation of
         the os-test authors. If all the good results in a row have the same
         output, all the good result cells are colored in the unanimous color.
         Otherwise, each different kind of good outcome is colored in an unique
         color.</p>
      <p><b>Unknown.</b> A cell is unknown if the output is known, but it has
         not yet been determined if the output is a good result. If all the
         unknown results in a row have the same output, all the unknown result
         cells are colored in the unanimous color. Otherwise, each different
         kind of unknown outcome is colored in an unique color.</p>
      <p><b>Bad.</b> A cell is bad if its output is neither good nor unknown. If
         all the bad results in a row have the same output, all the bad result
         cells are colored in the unanimous color. Otherwise, each different
         kind of bad outcome is colored in an unique color.</p>
      <p><b>§.</b> The § link on the left of each row links to that row.</p>
EOF
fi

if $suite_overview; then
  cat << EOF
      <h2 id="suites"><a href="#suites">Suites</a></h2>
      <p>os-test currently contains these suites:</p>
      <ul>
EOF
  for suite in $suite_list; do
    suite_dir="$suites_directory/$suite"
    cat << EOF
        <li><a href="$suite/$index_html#$suite">$suite</a> - $(head -1 -- "$suite_dir/README")</li>
EOF
  done
  cat << EOF
      </ul>
EOF
fi

if $suite_overview; then
  for outcome in $outcomes_unrated; do
    for os in $os_list_local; do
      eval "${os}_${outcome}=0"
      for suite in $suite_list; do
        value=$(cat "$html_directory/$suite/$os.$outcome")
        eval "${os}_${outcome}=\`expr \$${os}_${outcome} + $value || true\`"
      done
      echo "$(eval "echo \$${os}_${outcome}")" > "$page_directory/$os.$outcome"
    done
  done
  total=0
  for suite in $suite_list; do
    total=$(expr $total + $(cat "$html_directory/$suite/total") || true)
  done
  echo $total > "$page_directory/total"

  cat << EOF
      <h2 id="results"><a href="#results">Results</a></h2>
      <table class="big-comparison">
        <tr>
          <th></th>
EOF
  for os in $os_list; do
    if [ "$os" = . ]; then
      os_dir="."
      os=$(uname -s | tr '[:upper:]' '[:lower:]')
    else
      os_dir="$os_directory/$os"
    fi
    cat << EOF
          <th>$os<br />$(cat -- "$os_dir/uname.out")</th>
EOF
  done
  cat << EOF
        </tr>
EOF
  for suite in overall $suite_list; do
    if [ "$suite" != overall ]; then
      suite_link="<a href=\"$suite/$index_html#$suite\">"
      suite_link_end="</a>"
      result_link="<a href=\"$suite/$index_html#$suite\">"
    else
      suite_link=
      suite_link_end=
      result_link=
    fi
  cat << EOF
        <tr>
          <th id="overall-$suite"><a href="#overall-$suite">§</a>
            ${suite_link}${suite}${suite_link_end}</th>
EOF
    for os in $os_list_local; do
      if [ "$suite" = overall ]; then
        suite_data_directory="$page_directory"
      else
        suite_data_directory="$html_directory/$suite"
      fi
      value=$(cat "$suite_data_directory/$os.good")
      unknown=$(cat "$suite_data_directory/$os.unknown")
      unrated=$(cat "$suite_data_directory/$os.unrated")
      suite_total=$(cat "$suite_data_directory/total")
      os_total=$(expr "$suite_total" - $unknown - $unrated || true)
      if [ "$os_total" = 0 ]; then
        percent=100
      else
        percent=$(expr "$value" '*' 100 / "$os_total" || true)
      fi
      if [ "$value" = $os_total ]; then
        class=good
        style=
      else
        class=bad
        green=$(expr "$value" '*' 255 / "$os_total" || true)
        if [ "$green" -lt 128 ]; then green=128; fi
        style="background-color: rgb(255, $green, 128)"
      fi
      cat << EOF
          <td class="$class" style="$style">
            $os:<br>
            <span class="score">${result_link}${percent}%${suite_link_end}</span><br>
            ($value/$os_total)
          </td>
EOF
    done
  cat << EOF
        </tr>
EOF
  done
  cat << EOF
      </table>
EOF
  suite_list=
fi

for suite in $suite_list; do
  suite_dir="$suites_directory/$suite"
  cat << EOF
      <h2 id="$suite"><a href="#$suite">$suite</a></h2>
EOF
  if which markdown >/dev/null 2>&1; then
    markdown $suite_dir/README
  fi
  cat << EOF
      <table class="big-comparison">
        <tr>
          <th></th>
EOF
  for os in $os_list; do
    if [ "$os" = . ]; then
      os_dir="."
      os=$(uname -s | tr '[:upper:]' '[:lower:]')
    else
      os_dir="$os_directory/$os"
    fi
    cat << EOF
          <th>$os<br />$(cat -- "$os_dir/uname.out")</th>
EOF
  done
  cat << EOF
        </tr>
EOF
  file_list=$(cd "$suite_dir" && ls | grep '\.[ch]$')
  test_list=$(cd "$suite_dir" && ls -- *.c | sed -E 's/\.c$//' | sort)
  test_list=$(echo "$test_list" | sed -E -e "s,$suite/,,g" -e 's,\.c,,g')
  cp -t "$page_directory" -- $file_list
  for outcome in $outcomes_unrated; do
    for os in $os_list_local; do
      eval "${os}_${outcome}=0"
    done
  done
  total=0
  for test in $test_list; do
    total=$(expr $total + 1)
    cat << EOF
        <tr>
          <th id="$test"><a href="#$test">§</a> <a href="$test.c">$test</a></th>
EOF
    tmpdir=$(mktemp -dt results.XXXXXX)
    for outcome in $outcomes_unrated; do
      mkdir -- "$tmpdir/$outcome"
    done
    for os in $os_list; do
      if [ "$os" = . ]; then
        os_dir="."
      else
        os_dir="$os_directory/$os"
      fi
      if [ -e "$os_dir/$suite/$test.out" ]; then
        result=$(check_result "$suite" "$test" "$os_dir/$suite/$test.out")
        hash=$(cat "$os_dir/$suite/$test.out" | $checksum | tr -d ' -')
        if [ ! -e "$tmpdir/$result/$hash" ]; then
          variants=$(expr $(ls -- "$tmpdir/$result" | wc -l) + 1)
          echo "$variants" > "$tmpdir/$result/$hash"
        fi
      fi
    done
    for os in $os_list; do
      if [ "$os" = . ]; then
        os_dir="."
        os=$(uname -s | tr '[:upper:]' '[:lower:]')
      else
        os_dir="$os_directory/$os"
      fi
      if [ -e "$os_dir/$suite/$test.out" ]; then
        result=$(check_result "$suite" "$test" "$os_dir/$suite/$test.out")
        eval "${os}_${result}=\`expr \$${os}_${result} + 1\`"
        variants=$(ls -- "$tmpdir/$result" | wc -l)
        if [ $variants -le 1 ]; then
          class=$result
        else
          hash=$(cat "$os_dir/$suite/$test.out" | $checksum | tr -d ' -')
          variant=$(cat "$tmpdir/$result/$hash")
          class=$result-$variant
        fi
        cat << EOF
          <td class="$class">$os: $result$(cat "$os_dir/$suite/$test.out" | sed 's,^,<br />,g' | tr -d '\n')</td>
EOF
      else
        result=unrated # TODO: Maybe its own class.
        eval "${os}_${result}=\`expr \$${os}_${result} + 1\`"
        cat << EOF
          <td class="unrated">$os: no data</td>
EOF
      fi
    done
    rm -rf -- "$tmpdir"
    cat << EOF
        </tr>
EOF
  done
  cat << EOF
      </table>
EOF
  echo "$total" > "$page_directory/total"
  for outcome in $outcomes_unrated; do
    for os in $os_list_local; do
      echo "$(eval "echo \$${os}_${outcome}")" > "$page_directory/$os.$outcome"
    done
  done
done

if [ -n "${footer+x}" ]; then
  cat "$footer"
elif $enable_footer; then
 cat << \EOF
    </article>
  </body>
</html>
EOF
fi
