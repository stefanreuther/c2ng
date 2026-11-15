/**
  *  \file test/util/doc/summarizingverifiertest.cpp
  *  \brief Test for util::doc::SummarizingVerifier
  */

#include "util/doc/summarizingverifier.hpp"

#include "afl/io/internaltextwriter.hpp"
#include "afl/string/nulltranslator.hpp"
#include "afl/test/testrunner.hpp"

using afl::io::InternalTextWriter;
using afl::string::NullTranslator;
using util::doc::Index;
using util::doc::Verifier;

/** Simple test.
    A: create a SummarizingVerifier. Write one message. Write 1000 messages.
    E: message logged correctly in printMessage(). Output size does not increase significantly for multiple messages. */
AFL_TEST("util.doc.SummarizingVerifier", a)
{
    class Spy : public util::doc::SummarizingVerifier {
     public:
        using SummarizingVerifier::reportMessage;
    };
    Spy testee;

    // Message not present
    a.check("01. hasMessage", !testee.hasMessage(Verifier::Warn_UnresolvableContent));

    // Write a message
    Index idx;
    testee.reportMessage(Verifier::Info_UsedTags, idx, idx.root(), "xyzzy");

    // Print message
    {
        NullTranslator tx;
        InternalTextWriter out;
        testee.printSummary(idx, false, tx, out);
        a.checkEqual("11. content", afl::string::fromMemory(out.getContent()),
                     "Info: used tags\n"
                     "  xyzzy\n");
    }

    // Same thing, verbose
    {
        NullTranslator tx;
        InternalTextWriter out;
        testee.printSummary(idx, true, tx, out);
        a.checkEqual("21. content", afl::string::fromMemory(out.getContent()),
                     "Info: used tags\n"
                     "  (root): xyzzy\n");
    }

    // Write many more messages; output size does not increase
    for (int i = 0; i < 1000; ++i) {
        testee.reportMessage(Verifier::Info_UsedTags, idx, idx.root(), "narf");
    }
    {
        NullTranslator tx;
        InternalTextWriter out;
        testee.printSummary(idx, true, tx, out);
        a.checkEqual("31. content", afl::string::fromMemory(out.getContent()),
                     "Info: used tags\n"
                     "  (root) (+999): narf\n"
                     "  (root): xyzzy\n");
    }
}
