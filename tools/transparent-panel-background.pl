#!/usr/bin/env perl
use strict;
use warnings;

my %hidden = map { $_ => 1 } qw(
    top bottom left right topleft topright bottomleft bottomright center
    shadow-top shadow-bottom shadow-left shadow-right
    shadow-topleft shadow-topright shadow-bottomleft shadow-bottomright shadow-center
    thick-center
);

my ($input, $output) = @ARGV;
die "usage: $0 input.svgz output.svg\n" unless defined $input && defined $output;

open(my $in, '-|', 'gzip', '-dc', $input) or die "cannot read $input: $!\n";
my $svg = do { local $/; <$in> };
close($in);

$svg =~ s{<(g|rect|path)\b([^>]*?)(/?)>}{
    my ($tag, $attributes, $close) = ($1, $2, $3);
    if ($attributes =~ /\bid="([^"]+)"/ && $hidden{$1}) {
        if ($attributes !~ s/\bstyle="([^"]*)"/style="$1;opacity:0"/) {
            $attributes .= ' style="opacity:0"';
        }
    }
    "<$tag$attributes$close>";
}gse;

open(my $out, '>', $output) or die "cannot write $output: $!\n";
print $out $svg;
close($out);
